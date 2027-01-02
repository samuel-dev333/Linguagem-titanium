-- LuaJIT FFI binding for the Titanium C ABI.
local ffi = require("ffi")
ffi.cdef[[
  const char *titanium_compiler_version(void);
  int titanium_validate_source(const char *source, char *error_buffer, size_t error_buffer_size);
]]
local library = os.getenv("TITANIUM_LIBRARY") or "libtitanium.so"
local titanium = ffi.load(library)

local M = {}
function M.version()
  return ffi.string(titanium.titanium_compiler_version())
end
function M.validate(source)
  local error_buffer = ffi.new("char[2048]")
  local status = titanium.titanium_validate_source(source, error_buffer, 2048)
  if status ~= 0 then error(ffi.string(error_buffer), 2) end
  return true
end
return M
