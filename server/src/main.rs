//! PetStick's server: DATA (folder, /data), PORT (8095), TZ (Europe/Rome).

use petstick::{agent, channels, discover, router, App, Res};

/// Looks each hour, writes once a day.
async fn nightly(app: App, into: std::path::PathBuf) {
    let mut hour = tokio::time::interval(std::time::Duration::from_secs(3600));
    loop {
        hour.tick().await;
        let (a, to) = (app.clone(), into.clone());
        let day = app.local(petstick::now()).format("%Y-%m-%d").to_string();
        let done = match tokio::task::spawn_blocking(move || a.nightly(&to, &day).map_err(|e| e.to_string())).await {
            Ok(r) => r,
            Err(e) => Err(e.to_string()),
        };
        if let Err(e) = &done {
            eprintln!("petstick: nightly backup failed: {e}");
        }
        channels::backup(&app, done.is_ok(), petstick::now());
    }
}

#[tokio::main]
async fn main() -> Res<()> {
    let var = |k: &str, or: &str| std::env::var(k).unwrap_or_else(|_| or.into());
    let zone = var("TZ", "Europe/Rome").parse().unwrap_or(chrono_tz::Europe::Rome);
    let app = App::open(var("DATA", "/data").as_ref(), zone)?;
    tokio::spawn(agent::run(app.clone()));
    tokio::spawn(channels::run(app.clone()));
    let backups = std::path::PathBuf::from(var("PETSTICK_BACKUPS", "/backups"));
    if backups.is_dir() {
        tokio::spawn(nightly(app.clone(), backups));
    } else {
        println!("petstick: no folder {}, so no nightly backup", backups.display());
    }
    let port: u16 = var("PORT", "8095").parse()?;
    match tokio::net::UdpSocket::bind(("0.0.0.0", discover::PORT)).await {
        Ok(ears) => drop(tokio::spawn(discover::listen(app.clone(), ears, port))),
        Err(e) => eprintln!("petstick: new sticks will not be found, UDP {}: {e}", discover::PORT),
    }
    let at = format!("0.0.0.0:{port}");
    let listener = tokio::net::TcpListener::bind(&at).await?;
    println!("petstick {} on {at}", env!("CARGO_PKG_VERSION"));
    let mut term = tokio::signal::unix::signal(tokio::signal::unix::SignalKind::terminate())?;
    let stop = async move {
        tokio::select! { _ = term.recv() => {}, _ = tokio::signal::ctrl_c() => {} }
    };
    // Sticks hold their connection open, so stop without waiting for them.
    tokio::select! { r = axum::serve(listener, router(app)) => r?, _ = stop => {} }
    Ok(())
}
