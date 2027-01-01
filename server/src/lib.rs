pub mod agent;
mod app;
pub mod cards;
pub mod channels;
pub mod director;
pub mod discover;
pub mod guide;
pub mod life;
mod site;
mod look;
mod manual;
pub mod maker;
mod metrics;
mod diary;
mod html;
mod link;
mod pages;
mod store;
mod system;
pub mod tune;
pub mod tree;
pub mod voice;

pub use app::{App, HomeRow};
pub use store::{now, Home, Res};

use axum::routing::{get, post};
use axum::Router;

pub fn router(app: App) -> Router {
    Router::new()
        .route("/api/desk/pair", post(link::pair))
        .route("/ws/desk", get(link::desk))
        .route("/health", get(|| async { "ok" }))
        .route("/", get(pages::hub))
        .route("/style.css", get(html::style))
        .route("/favicon.svg", get(html::favicon))
        .route("/manifest.json", get(html::manifest))
        .route("/guide.png", get(guide::sheet))
        .route("/growth.png", get(guide::growth_sheet))
        .route("/manual", get(manual::manual))
        .route("/p/{slug}", get(pages::blog))
        .route("/p/{slug}/pics", get(pages::pictures))
        .route("/p/{slug}/tree", get(tree::page))
        .route("/p/{slug}/life", get(life::page))
        .route("/p/{slug}/cards", get(cards::page))
        .route("/p/{slug}/card/{file}", get(cards::svg))
        .route("/p/{slug}/site", get(site::page))
        .route("/p/{slug}/site/redo", post(site::redo))
        .route("/p/{slug}/life/ai", post(life::ai_act))
        .route("/p/{slug}/show", get(pages::show))
        .route("/p/{slug}/pic/{file}", get(pages::picture))
        .route("/login", get(system::login_page).post(system::login))
        .route("/logout", post(system::logout))
        .route("/add", get(system::add).post(system::add_code))
        .route("/system", get(system::basics))
        .route("/system/basics", get(system::basics).post(system::set_basics))
        .route("/system/ai", get(system::ai))
        .route("/system/server", get(system::server))
        .route("/system/order", post(system::order))
        .route("/system/full-backup", get(system::full_backup))
        .route("/h/{slug}", get(system::home))
        .route("/h/{slug}/export/{gen}", get(system::export))
        .route("/h/{slug}/tell", post(channels::page::tell))
        .route("/h/{slug}/maker", post(maker::act))
        .route("/h/{slug}/tunes/search", get(system::tune_search))
        .route("/h/{slug}/tunes/pick", post(system::tune_pick))
        .route("/system/channels", get(channels::page::system).post(channels::page::set_system))
        .route("/system/brain", get(director::page).post(director::set_page))
        .route("/system/speech", get(voice::page).post(voice::set_page))
        .route("/h/{slug}/{action}", post(system::act))
        .with_state(app)
}
