//! A stick that belongs to nobody asks its network who keeps pets, and gets a code
//! to pair with. It asks `petstick?1`; the answer is `petstick!1 <web port> <code>`.

use crate::App;
use std::collections::HashMap;
use std::net::IpAddr;
use std::time::{Duration, Instant};
use tokio::net::UdpSocket;

/// Fixed: the stick has nowhere to type another.
pub const PORT: u16 = 8095;

/// One code per asker in this long, and no more askers than this at once, so a
/// loud network cannot fill the table.
const PAUSE: Duration = Duration::from_secs(5);
const ASKERS: usize = 32;

/// On unless switched off in System.
pub fn finds(app: &App) -> bool {
    app.get("find").as_deref() != Some("off")
}

/// Only the network at home.
fn near(ip: IpAddr) -> bool {
    match ip {
        IpAddr::V4(a) => a.is_private() || a.is_loopback() || a.is_link_local(),
        IpAddr::V6(a) => a.is_loopback(),
    }
}

pub async fn listen(app: App, sock: UdpSocket, web: u16) {
    let mut told: HashMap<IpAddr, Instant> = HashMap::new();
    let mut buf = [0; 32];
    loop {
        let Ok((n, from)) = sock.recv_from(&mut buf).await else {
            tokio::time::sleep(Duration::from_secs(1)).await;
            continue;
        };
        // no password, no owner: nothing is handed out yet
        if &buf[..n] != b"petstick?1" || !near(from.ip()) || !app.has_password() || !finds(&app) {
            continue;
        }
        told.retain(|_, t| t.elapsed() < PAUSE);
        if told.len() >= ASKERS || told.contains_key(&from.ip()) {
            continue;
        }
        let Ok(code) = app.new_code(None) else { continue };
        if sock.send_to(format!("petstick!1 {web} {code}").as_bytes(), from).await.is_ok() {
            told.insert(from.ip(), Instant::now());
            app.log(&format!("offered a code to a stick at {}", from.ip()));
        }
    }
}
