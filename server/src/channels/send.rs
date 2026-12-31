//! The four ways out. An error says why, and never carries a key.

use super::{Channel, Config};
use lettre::message::{header::ContentType, Attachment, Mailbox, MultiPart, SinglePart};
use lettre::transport::smtp::authentication::Credentials;
use lettre::{AsyncSmtpTransport, AsyncTransport, Message, Tokio1Executor};
use reqwest::multipart::{Form, Part};
use serde_json::{json, Value};
use std::time::Duration;

const WAIT: Duration = Duration::from_secs(15);

pub(crate) fn client(wait: Duration) -> Result<reqwest::Client, String> {
    reqwest::Client::builder()
        .user_agent("M5PetStick")
        .redirect(reqwest::redirect::Policy::none())
        .timeout(wait)
        .build()
        .map_err(plain)
}

/// Without the address, which may hold a token.
pub(crate) fn plain(e: reqwest::Error) -> String {
    e.without_url().to_string()
}

pub(crate) fn telegram(c: &Channel, method: &str) -> String {
    let api = if c.api.is_empty() { "https://api.telegram.org" } else { &c.api };
    format!("{api}/bot{}/{method}", c.key)
}

async fn answered(r: reqwest::RequestBuilder) -> Result<(), String> {
    let status = r.send().await.map_err(plain)?.status();
    if status.is_success() {
        return Ok(());
    }
    Err(format!("the server answered {}", status.as_u16()))
}

fn png(bytes: Vec<u8>) -> Result<Part, String> {
    Part::bytes(bytes).file_name("him.png").mime_str("image/png").map_err(plain)
}

/// The words people may say to him, as buttons.
fn keyboard() -> Value {
    json!({ "keyboard": [["how are you", "picture"], ["where are you", "come home"], ["hush"]], "resize_keyboard": true })
}

pub(crate) async fn send(cfg: &Config, c: &Channel, chat: i64, name: &str, words: &str, picture: Option<Vec<u8>>) -> Result<(), String> {
    let http = client(WAIT)?;
    match c.kind.as_str() {
        "telegram" => {
            // A stranger gets no buttons.
            let buttons = c.chats.iter().any(|x| x.ok && x.id == chat).then(keyboard);
            match picture {
                None => {
                    let mut body = json!({ "chat_id": chat, "text": words });
                    if let Some(k) = buttons {
                        body["reply_markup"] = k;
                    }
                    answered(http.post(telegram(c, "sendMessage")).json(&body)).await
                }
                Some(p) => {
                    let mut form = Form::new().text("chat_id", chat.to_string()).text("caption", words.to_string()).part("photo", png(p)?);
                    if let Some(k) = buttons {
                        form = form.text("reply_markup", k.to_string());
                    }
                    answered(http.post(telegram(c, "sendPhoto")).multipart(form)).await
                }
            }
        }
        "ntfy" => {
            let url = format!("{}/{}", cfg.ntfy.server.trim_end_matches('/'), c.key);
            let r = match picture {
                None => http.post(url).query(&[("title", name)]).body(words.to_string()),
                Some(p) => http.put(url).query(&[("title", name), ("message", words), ("filename", "him.png")]).body(p),
            };
            let r = if cfg.ntfy.token.is_empty() { r } else { r.bearer_auth(&cfg.ntfy.token) };
            answered(r).await
        }
        "discord" => {
            let body = json!({ "content": words, "allowed_mentions": { "parse": [] } });
            match picture {
                None => answered(http.post(&c.key).json(&body)).await,
                Some(p) => {
                    let form = Form::new().text("payload_json", body.to_string()).part("files[0]", png(p)?);
                    answered(http.post(&c.key).multipart(form)).await
                }
            }
        }
        "slack" => answered(http.post(&c.key).json(&json!({ "text": format!("*{name}*: {words}") }))).await,
        "pushover" => {
            let Some((token, user)) = c.key.split_once(':') else {
                return Err("Pushover key must be app_token:user_key".into());
            };
            answered(http.post("https://api.pushover.net/1/messages.json").form(&[("token", token), ("user", user), ("title", name), ("message", words)])).await
        }
        "webhook" => answered(http.post(&c.key).json(&json!({ "pet": name, "text": words }))).await,
        "email" => mail(cfg, c, name, words, picture).await,
        _ => Err("an unknown kind of channel".into()),
    }
}

async fn mail(cfg: &Config, c: &Channel, name: &str, words: &str, picture: Option<Vec<u8>>) -> Result<(), String> {
    let m = &cfg.mail;
    if m.host.is_empty() {
        return Err("no mail account is set in System".into());
    }
    let from = if m.from.is_empty() { &m.user } else { &m.from };
    let from: Mailbox = from.parse().map_err(|_| "the sender's address is not one".to_string())?;
    let to: Mailbox = c.to.parse().map_err(|_| "the address to write to is not one".to_string())?;
    let text = SinglePart::plain(words.to_string());
    let body = match picture {
        None => MultiPart::mixed().singlepart(text),
        Some(p) => {
            let kind = ContentType::parse("image/png").map_err(|e| e.to_string())?;
            MultiPart::mixed().singlepart(text).singlepart(Attachment::new("him.png".into()).body(p, kind))
        }
    };
    let letter = Message::builder().from(from).to(to).subject(name).multipart(body).map_err(|e| e.to_string())?;
    type Smtp = AsyncSmtpTransport<Tokio1Executor>;
    let transport = match m.tls.as_str() {
        "none" => Smtp::builder_dangerous(&m.host),
        "starttls" => Smtp::starttls_relay(&m.host).map_err(|e| e.to_string())?,
        _ => Smtp::relay(&m.host).map_err(|e| e.to_string())?,
    };
    let transport = transport.port(m.port).timeout(Some(WAIT));
    let transport = if m.user.is_empty() {
        transport
    } else {
        transport.credentials(Credentials::new(m.user.clone(), m.password.clone()))
    };
    transport.build().send(letter).await.map(|_| ()).map_err(|e| e.to_string())
}
