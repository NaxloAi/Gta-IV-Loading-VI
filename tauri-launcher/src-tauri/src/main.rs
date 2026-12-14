#![cfg_attr(not(debug_assertions), windows_subsystem = "windows")]
use std::{fs, path::PathBuf, process::Command, sync::atomic::{AtomicU64, Ordering}};
use std::os::windows::process::CommandExt;

// The already tested native core and offline payload are embedded, not fetched.
const BACKEND: &[u8] = include_bytes!("../../../dist/GtaIVLoadingVI-Launcher.exe");
static NEXT: AtomicU64 = AtomicU64::new(0);

#[tauri::command]
async fn run_operation(operation: String, folder: String) -> Result<String, String> {
    if !["offline", "online", "remove", "status"].contains(&operation.as_str()) { return Err("Invalid operation".into()); }
    if folder.trim().is_empty() { return Err("ابتدا پوشه بازی را انتخاب کنید.".into()); }
    tauri::async_runtime::spawn_blocking(move || {
        let root = PathBuf::from(folder);
        if !root.join("vodka.exe").is_file() { return Err("فایل vodka.exe در این پوشه پیدا نشد.".to_string()); }
        let tmp = std::env::temp_dir().join(format!("gtaivloading-{}-{}", std::process::id(), NEXT.fetch_add(1, Ordering::Relaxed)));
        fs::create_dir(&tmp).map_err(|e| e.to_string())?;
        let exe = tmp.join("backend.exe");
        let result = (|| {
            fs::write(&exe, BACKEND).map_err(|e| e.to_string())?;
            let output = Command::new(&exe).arg(format!("--{operation}")).arg(&root)
                .creation_flags(0x08000000).output().map_err(|e| e.to_string())?;
            let text = String::from_utf8_lossy(&output.stdout).trim().to_owned();
            if output.status.success() { Ok(if text.is_empty() { "عملیات با موفقیت انجام شد.".into() } else { text }) }
            else { Err(if text.is_empty() { format!("عملیات ناموفق بود ({}).", output.status) } else { text }) }
        })();
        let _ = fs::remove_dir_all(&tmp);
        result
    }).await.map_err(|e| e.to_string())?
}
fn main() {
    tauri::Builder::default().plugin(tauri_plugin_dialog::init())
        .invoke_handler(tauri::generate_handler![run_operation])
        .run(tauri::generate_context!()).expect("failed to run launcher");
}
