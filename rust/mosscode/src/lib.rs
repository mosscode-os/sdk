//! Mosscode SDK for Rust: WebAssembly apps for the Mosscode OS.
//!
//! Apps are `no_std` without an allocator, like the C apps: one 64 KiB
//! memory, 8 KiB of it stack. [`sys`] has every import of the gate as it is
//! (generated from `include/mosscode.h`); the functions here wrap the common
//! ones with `&str`, slices and `Result`. Texts handed to the OS are copied
//! into a buffer on the stack with a closing NUL ([`MAX_TEXT`] bytes at most;
//! longer ones are cut at a character boundary).
//!
//! ```ignore
//! #![no_std]
//! #![no_main]
//! use mosscode::{ui, Result};
//!
//! fn main() -> Result<()> {
//!     ui::add(ui::ROOT, ui::Kind::Heading, "Hallo")?;
//!     loop {
//!         if ui::next_event(ui::WAIT_FOREVER)?.kind == ui::EventKind::Quit {
//!             return Ok(());
//!         }
//!     }
//! }
//! mosscode::app!(main);
//! ```
#![no_std]

pub mod sys;

use core::fmt;

/// Error codes of the OS (`MC_ERR_*`, negative).
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Error(pub i32);

impl Error {
    pub const INVALID_ARG: Error = Error(sys::MC_ERR_INVALID_ARG);
    pub const INVALID_STATE: Error = Error(sys::MC_ERR_INVALID_STATE);
    pub const DENIED: Error = Error(sys::MC_ERR_DENIED);
    pub const QUOTA: Error = Error(sys::MC_ERR_QUOTA);
    pub const NOT_FOUND: Error = Error(sys::MC_ERR_NOT_FOUND);
    pub const NOT_SUPPORTED: Error = Error(sys::MC_ERR_NOT_SUPPORTED);
    pub const BUF_TOO_SMALL: Error = Error(sys::MC_ERR_BUF_TOO_SMALL);
    pub const FULL: Error = Error(sys::MC_ERR_FULL);
    pub const IO: Error = Error(sys::MC_ERR_IO);
    pub const TIMEOUT: Error = Error(sys::MC_ERR_TIMEOUT);
}

pub type Result<T> = core::result::Result<T, Error>;

#[inline]
fn check(r: i32) -> Result<()> {
    if r == 0 {
        Ok(())
    } else {
        Err(Error(r))
    }
}

/// A length (>= 0) or an error (< 0), as many imports return.
#[inline]
fn length(r: i32) -> Result<usize> {
    if r >= 0 {
        Ok(r as usize)
    } else {
        Err(Error(r))
    }
}

/// Longest text handed to the OS in one call (a text area holds 500 characters).
pub const MAX_TEXT: usize = 1024;

/// A text with a closing NUL in a fixed buffer, for the OS and for building
/// texts without an allocator (it implements `core::fmt::Write`).
pub struct Text<const N: usize> {
    buf: [u8; N],
    len: usize,
}

impl<const N: usize> Text<N> {
    pub const fn new() -> Self {
        Text { buf: [0; N], len: 0 }
    }

    /// `s` (cut at a character boundary if it does not fit).
    pub fn from(s: &str) -> Self {
        let mut t = Self::new();
        t.push(s);
        t
    }

    /// Appends as much of `s` as fits; false if something was cut off.
    pub fn push(&mut self, s: &str) -> bool {
        let room = N.saturating_sub(1 + self.len);
        let mut take = s.len().min(room);
        while take > 0 && !s.is_char_boundary(take) {
            take -= 1;
        }
        self.buf[self.len..self.len + take].copy_from_slice(&s.as_bytes()[..take]);
        self.len += take;
        if N > 0 {
            self.buf[self.len] = 0;
        }
        take == s.len()
    }

    pub fn clear(&mut self) {
        self.len = 0;
        if N > 0 {
            self.buf[0] = 0;
        }
    }

    pub fn as_str(&self) -> &str {
        // only whole characters are ever stored
        core::str::from_utf8(&self.buf[..self.len]).unwrap_or("")
    }

    pub fn as_ptr(&self) -> *const u8 {
        self.buf.as_ptr()
    }

    /// The buffer for an import that writes a NUL-terminated text into it.
    fn fill(&mut self, f: impl FnOnce(*mut u8, u32) -> i32) -> Result<&str> {
        if N == 0 {
            return Err(Error::BUF_TOO_SMALL);
        }
        let r = f(self.buf.as_mut_ptr(), N as u32);
        self.buf[N - 1] = 0;
        self.len = self.buf.iter().position(|&b| b == 0).unwrap_or(0);
        while self.len > 0 && core::str::from_utf8(&self.buf[..self.len]).is_err() {
            self.len -= 1;
        }
        self.buf[self.len] = 0;
        if r < 0 && r != sys::MC_ERR_NOT_FOUND {
            Err(Error(r))
        } else {
            Ok(self.as_str())
        }
    }
}

impl<const N: usize> fmt::Write for Text<N> {
    fn write_str(&mut self, s: &str) -> fmt::Result {
        if self.push(s) {
            Ok(())
        } else {
            Err(fmt::Error)
        }
    }
}

/// Calls `f` with `s` as a NUL-terminated text.
fn with_c<R>(s: &str, f: impl FnOnce(*const u8) -> R) -> R {
    let t = Text::<MAX_TEXT>::from(s);
    f(t.as_ptr())
}

/// Ends `app_main` with the result of `main` (0 or the error code).
#[macro_export]
macro_rules! app {
    ($main:path) => {
        #[no_mangle]
        pub extern "C" fn app_main() -> i32 {
            match $main() {
                Ok(()) => 0,
                Err(e) => e.0,
            }
        }
    };
}

#[cfg(all(feature = "panic-handler", target_family = "wasm"))]
#[panic_handler]
fn panic(_: &core::panic::PanicInfo) -> ! {
    core::arch::wasm32::unreachable() // a trap: the OS ends the app and books a crash
}

/// A line in the log of the OS.
pub fn log(text: &str) {
    with_c(text, |p| unsafe { sys::mc_log(p) })
}

/// A notification in the status bar (needs NOTIFY).
pub fn notify(text: &str) -> Result<()> {
    with_c(text, |p| check(unsafe { sys::mc_notify(p) }))
}

/// Milliseconds since the start of the device.
pub fn now_ms() -> i64 {
    unsafe { sys::mc_time_now_ms() }
}

/// Local date and time (`MC_ERR_NOT_FOUND` while the clock is not set).
#[repr(C)]
#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub struct DateTime {
    pub year: i16,
    pub month: i8,
    pub day: i8,
    pub hour: i8,
    pub minute: i8,
    pub second: i8,
    pub weekday: i8, // 0 = Monday
}

pub fn local_time() -> Result<DateTime> {
    let mut dt = DateTime::default();
    check(unsafe { sys::mc_time_local(&mut dt as *mut DateTime as *mut core::ffi::c_void) })?;
    Ok(dt)
}

/// The app's own key/value store: the value of `key` into `buf`, its length.
pub fn kv_get(key: &str, buf: &mut [u8]) -> Result<usize> {
    with_c(key, |k| length(unsafe { sys::mc_kv_get(k, buf.as_mut_ptr() as *mut _, buf.len() as u32) }))
}

pub fn kv_set(key: &str, value: &[u8]) -> Result<()> {
    with_c(key, |k| check(unsafe { sys::mc_kv_set(k, value.as_ptr() as *const _, value.len() as u32) }))
}

/// Text `key` of the app in the active language (assets/strings.txt or the
/// language pack); not found: the key itself.
pub fn text<'a, const N: usize>(key: &str, out: &'a mut Text<N>) -> &'a str {
    let r = with_c(key, |k| out.fill(|b, n| unsafe { sys::mc_text(k, b, n) }).map(|s| s.len()));
    if r.is_err() {
        out.clear();
        out.push(key);
    }
    out.as_str()
}

/// Text for the number `n`: `key.one`, `key.few`, … or `key.other` (gate ABI 0.22).
pub fn text_n<'a, const N: usize>(key: &str, n: u32, out: &'a mut Text<N>) -> &'a str {
    let r = with_c(key, |k| out.fill(|b, sz| unsafe { sys::mc_text_n(k, n, b, sz) }).map(|s| s.len()));
    if r.is_err() {
        out.clear();
        out.push(key);
    }
    out.as_str()
}

/// Fills the placeholders {1} .. {9} of `template` with `args` (as the OS does).
pub fn format<const N: usize>(out: &mut Text<N>, template: &str, args: &[&str]) {
    out.clear();
    let b = template.as_bytes();
    let mut i = 0;
    let mut start = 0;
    while i < b.len() {
        if b[i] == b'{' && i + 2 < b.len() && (b'1'..=b'9').contains(&b[i + 1]) && b[i + 2] == b'}' {
            out.push(&template[start..i]);
            let k = (b[i + 1] - b'1') as usize;
            if let Some(a) = args.get(k) {
                out.push(a);
            }
            i += 3;
            start = i;
        } else {
            i += 1;
        }
    }
    out.push(&template[start..]);
}

/// The decimal digits of `v`.
pub fn itoa(v: i32, out: &mut Text<12>) -> &str {
    use fmt::Write;
    out.clear();
    let _ = write!(out, "{}", v);
    out.as_str()
}

/// User interface: widgets by id, events from a queue.
pub mod ui {
    use super::*;

    #[derive(Clone, Copy, Debug, PartialEq, Eq)]
    pub struct Id(pub i32);

    pub const ROOT: Id = Id(sys::MC_UI_ROOT);
    pub const WAIT_FOREVER: u32 = sys::MC_UI_WAIT_FOREVER;

    /// Widget kinds (`MC_UI_*`).
    #[derive(Clone, Copy, Debug, PartialEq, Eq)]
    #[repr(i32)]
    pub enum Kind {
        Text = 1,
        Heading = 2,
        Button = 3,
        Switch = 4,
        List = 5,
        ListItem = 6,
        Progress = 7,
        Slider = 8,
        Big = 9,
        Input = 10,
        Page = 11,
        Card = 12,
        Bubble = 13,
        Choice = 14,
        Chips = 15,
        Divider = 16,
        Image = 17,
        Qr = 18,
        TextArea = 19,
        Tabs = 20,
    }

    #[derive(Clone, Copy, Debug, PartialEq, Eq)]
    pub enum EventKind {
        Click,
        Change,
        Foreground,
        Background,
        Quit,
        Tap,
        Other(i32),
    }

    #[derive(Clone, Copy, Debug, PartialEq, Eq)]
    pub struct Event {
        pub kind: EventKind,
        pub id: Id,
        pub value: i32,
    }

    #[repr(C)]
    struct RawEvent {
        kind: i32,
        id: i32,
        value: i32,
    }

    pub fn add(parent: Id, kind: Kind, text: &str) -> Result<Id> {
        let mut id = 0;
        with_c(text, |t| check(unsafe { sys::mc_ui_add(parent.0, kind as i32, t, &mut id) }))?;
        Ok(Id(id))
    }

    pub fn set_text(id: Id, text: &str) -> Result<()> {
        with_c(text, |t| check(unsafe { sys::mc_ui_set_text(id.0, t) }))
    }

    pub fn set_value(id: Id, value: i32) -> Result<()> {
        check(unsafe { sys::mc_ui_set_value(id.0, value) })
    }

    pub fn value(id: Id) -> Result<i32> {
        let mut v = 0;
        check(unsafe { sys::mc_ui_get_value(id.0, &mut v) })?;
        Ok(v)
    }

    /// The text of an input into `out`.
    pub fn get_text<'a, const N: usize>(id: Id, out: &'a mut Text<N>) -> Result<&'a str> {
        out.fill(|b, n| unsafe { sys::mc_ui_get_text(id.0, b, n) })
    }

    pub fn remove(id: Id) -> Result<()> {
        check(unsafe { sys::mc_ui_remove(id.0) })
    }

    /// An `MC_ICON_*` symbol at the widget (a list row, a switch).
    pub fn set_icon(id: Id, icon: &str) -> Result<()> {
        with_c(icon, |t| check(unsafe { sys::mc_ui_set_icon(id.0, t) }))
    }

    /// The next event, waiting up to `timeout_ms` (`Err(Error::TIMEOUT)`).
    pub fn next_event(timeout_ms: u32) -> Result<Event> {
        let mut raw = RawEvent { kind: 0, id: 0, value: 0 };
        check(unsafe { sys::mc_ui_next_event(&mut raw as *mut RawEvent as *mut core::ffi::c_void, timeout_ms) })?;
        let kind = match raw.kind {
            1 => EventKind::Click,
            2 => EventKind::Change,
            3 => EventKind::Foreground,
            4 => EventKind::Background,
            5 => EventKind::Quit,
            6 => EventKind::Tap,
            k => EventKind::Other(k),
        };
        Ok(Event { kind, id: Id(raw.id), value: raw.value })
    }
}
