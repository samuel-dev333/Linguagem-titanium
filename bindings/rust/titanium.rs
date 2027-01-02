//! Rust adapter for Titanium ABI 27. The C ABI is the only stable binary boundary.
use std::ffi::{CStr, c_char};
use std::os::raw::c_int;

#[repr(C)]
struct VersionInfo {
    struct_size: u32,
    abi_major: u32,
    abi_minor: u32,
    abi_patch: u32,
    reserved: [u32; 4],
    compiler_version: *const c_char,
}

#[repr(C)]
struct BytesView {
    data: *const u8,
    size: u64,
}

#[repr(C)]
struct MutableBytes {
    data: *mut u8,
    capacity: u64,
}

#[link(name = "titanium")]
unsafe extern "C" {
    fn titanium_abi_get_version(info: *mut VersionInfo) -> c_int;
    fn titanium_abi_validate_source(
        source: BytesView,
        error_buffer: MutableBytes,
        error_required: *mut u64,
    ) -> c_int;
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct AbiVersion {
    pub major: u32,
    pub minor: u32,
    pub patch: u32,
    pub compiler: String,
}

pub fn version() -> Result<AbiVersion, String> {
    let mut info = VersionInfo {
        struct_size: std::mem::size_of::<VersionInfo>() as u32,
        abi_major: 0,
        abi_minor: 0,
        abi_patch: 0,
        reserved: [0; 4],
        compiler_version: std::ptr::null(),
    };
    let status = unsafe { titanium_abi_get_version(&mut info) };
    if status != 0 {
        return Err(format!("TABI version query failed: status {status}"));
    }
    let compiler = if info.compiler_version.is_null() {
        String::new()
    } else {
        unsafe { CStr::from_ptr(info.compiler_version) }
            .to_string_lossy()
            .into_owned()
    };
    Ok(AbiVersion {
        major: info.abi_major,
        minor: info.abi_minor,
        patch: info.abi_patch,
        compiler,
    })
}

pub fn validate(source: &str) -> Result<(), String> {
    let bytes = source.as_bytes();
    let mut diagnostic = [0_u8; 2048];
    let mut required = 0_u64;
    let input = BytesView {
        data: bytes.as_ptr(),
        size: bytes.len() as u64,
    };
    let output = MutableBytes {
        data: diagnostic.as_mut_ptr(),
        capacity: diagnostic.len() as u64,
    };
    let status = unsafe {
        titanium_abi_validate_source(input, output, &mut required)
    };
    if status == 0 {
        Ok(())
    } else {
        let end = diagnostic.iter().position(|&byte| byte == 0)
            .unwrap_or(diagnostic.len());
        Err(String::from_utf8_lossy(&diagnostic[..end]).into_owned())
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn reports_tabi_major_27() {
        assert_eq!(version().unwrap().major, 27);
    }

    #[test]
    fn validates_source() {
        assert!(validate("print(\"Rust TABI\");").is_ok());
        assert!(validate("print(\"broken);").is_err());
    }
}
