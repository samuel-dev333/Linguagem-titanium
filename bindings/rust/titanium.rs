//! Minimal Rust binding for Titanium's stable C ABI.
use std::ffi::{CStr, CString};
use std::os::raw::{c_char, c_int};

#[link(name = "titanium")]
unsafe extern "C" {
    fn titanium_compiler_version() -> *const c_char;
    fn titanium_validate_source(
        source: *const c_char,
        error_buffer: *mut c_char,
        error_buffer_size: usize,
    ) -> c_int;
}

pub fn version() -> String {
    unsafe { CStr::from_ptr(titanium_compiler_version()) }
        .to_string_lossy()
        .into_owned()
}

pub fn validate(source: &str) -> Result<(), String> {
    let source = CString::new(source).map_err(|e| e.to_string())?;
    let mut error = [0_i8; 2048];
    let status = unsafe {
        titanium_validate_source(source.as_ptr(), error.as_mut_ptr(), error.len())
    };
    if status == 0 {
        Ok(())
    } else {
        let message = unsafe { CStr::from_ptr(error.as_ptr()) };
        Err(message.to_string_lossy().into_owned())
    }
}
