
#![allow(unsafe_code)]

use std::{
    ffi::{CStr, CString, c_char},
    panic::{catch_unwind, AssertUnwindSafe},
    ptr,
};

use crate::{
    format, minify,
    IndentStyle, MinifyOptions, Options, RenameMode,
};

#[repr(C)]
pub struct TemprResult {
    pub output: *mut c_char,
    pub error: *mut c_char,
}

fn into_c_string(value: String) -> *mut c_char {
    match CString::new(value) {
        Ok(value) => value.into_raw(),
        Err(_) => ptr::null_mut(),
    }
}

fn make_result(result: Result<String, crate::Error>) -> TemprResult {
    match result {
        Ok(output) => TemprResult {
            output: into_c_string(output),
            error: ptr::null_mut(),
        },
        Err(error) => TemprResult {
            output: ptr::null_mut(),
            error: into_c_string(error.to_string()),
        },
    }
}

fn make_panic_result() -> TemprResult {
    TemprResult {
        output: ptr::null_mut(),
        error: into_c_string("Tempr encountered an internal panic".to_string()),
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn tempr_format(
    source: *const c_char,
    indent_style: u32,
    indent_width: u32,
    column_width: u32,
    remove_types: bool,
) -> TemprResult {
    if source.is_null() {
        return make_result(Err(crate::Error::ParserFailure));
    }

    let result = catch_unwind(AssertUnwindSafe(|| {
        let source = unsafe { CStr::from_ptr(source) };

        let Ok(source) = source.to_str() else {
            return make_result(Err(crate::Error::ParserFailure));
        };

        let indent_style = match indent_style {
            0 => IndentStyle::Spaces,
            1 => IndentStyle::Tabs,
            _ => return make_result(Err(crate::Error::InvalidOptions)),
        };

        let options = Options {
            indent_style,
            indent_width,
            column_width,
            remove_types,
        };

        make_result(format(source, options))
    }));

    result.unwrap_or_else(|_| make_panic_result())
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn tempr_minify(
    source: *const c_char,
    rename_locals: u32,
    remove_types: bool,
) -> TemprResult {
    if source.is_null() {
        return make_result(Err(crate::Error::ParserFailure));
    }

    let result = catch_unwind(AssertUnwindSafe(|| {
        let source = unsafe { CStr::from_ptr(source) };

        let Ok(source) = source.to_str() else {
            return make_result(Err(crate::Error::ParserFailure));
        };

        let rename_locals = match rename_locals {
            0 => None,
            1 => Some(RenameMode::Shortest),
            2 => Some(RenameMode::Unique),
            _ => return make_result(Err(crate::Error::InvalidOptions)),
        };

        let options = MinifyOptions {
            rename_locals,
            remove_types,
        };

        make_result(minify(source, options))
    }));

    result.unwrap_or_else(|_| make_panic_result())
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn tempr_result_free(result: TemprResult) {
    if !result.output.is_null() {
        unsafe {
            drop(CString::from_raw(result.output));
        }
    }

    if !result.error.is_null() {
        unsafe {
            drop(CString::from_raw(result.error));
        }
    }
}
