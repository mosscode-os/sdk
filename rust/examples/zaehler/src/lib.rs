//! Counter in Rust: two buttons, the count stays in the app's store, a
//! notification at every ten. The same app as the C counter.
#![no_std]

use mosscode::{ui, Result, Text};

fn show(number: ui::Id, taps: ui::Id, count: i32) -> Result<()> {
    let mut digits = Text::<12>::new();
    ui::set_text(number, mosscode::itoa(count, &mut digits))?;
    let mut template = Text::<64>::new();
    let mut line = Text::<64>::new();
    let t = mosscode::text_n("taps", count.unsigned_abs(), &mut template);
    mosscode::format(&mut line, t, &[digits.as_str()]);
    ui::set_text(taps, line.as_str())
}

fn main() -> Result<()> {
    let mut stored = [0u8; 4];
    let mut count = match mosscode::kv_get("count", &mut stored) {
        Ok(4) => i32::from_le_bytes(stored),
        _ => 0,
    };
    let mut t = Text::<128>::new();
    match ui::add(ui::ROOT, ui::Kind::Heading, mosscode::text("title", &mut t)) {
        Err(e) if e == mosscode::Error::NOT_SUPPORTED => return Ok(()), // no display
        r => r?,
    };
    ui::add(ui::ROOT, ui::Kind::Text, mosscode::text("sub", &mut t))?;
    let number = ui::add(ui::ROOT, ui::Kind::Big, "")?;
    let taps = ui::add(ui::ROOT, ui::Kind::Text, "")?;
    let plus = ui::add(ui::ROOT, ui::Kind::Button, "+1")?;
    let minus = ui::add(ui::ROOT, ui::Kind::Button, "−1")?;
    let reset = ui::add(ui::ROOT, ui::Kind::Button, mosscode::text("reset", &mut t))?;
    show(number, taps, count)?;
    mosscode::log("Zähler (Rust) gestartet");

    loop {
        let ev = ui::next_event(ui::WAIT_FOREVER)?;
        match ev.kind {
            ui::EventKind::Quit => return Ok(()),
            ui::EventKind::Click if ev.id == plus => count += 1,
            ui::EventKind::Click if ev.id == minus => count -= 1,
            ui::EventKind::Click if ev.id == reset => count = 0,
            _ => continue,
        }
        mosscode::kv_set("count", &count.to_le_bytes())?;
        if count != 0 && count % 10 == 0 {
            let mut digits = Text::<12>::new();
            let mut msg = Text::<64>::new();
            let d = mosscode::itoa(count, &mut digits);
            mosscode::format(&mut msg, mosscode::text("reached", &mut t), &[d]);
            let _ = mosscode::notify(msg.as_str());
        }
        show(number, taps, count)?;
    }
}

mosscode::app!(main);
