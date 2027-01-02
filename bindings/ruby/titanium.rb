# Ruby Fiddle binding for the Titanium C ABI.
require "fiddle"

module Titanium
  library = ENV.fetch("TITANIUM_LIBRARY", "libtitanium.so")
  handle = Fiddle.dlopen(library)

  VERSION = Fiddle::Function.new(
    handle["titanium_compiler_version"], [], Fiddle::TYPE_VOIDP
  )
  VALIDATE = Fiddle::Function.new(
    handle["titanium_validate_source"],
    [Fiddle::TYPE_VOIDP, Fiddle::TYPE_VOIDP, Fiddle::TYPE_SIZE_T],
    Fiddle::TYPE_INT
  )

  def self.version
    Fiddle::Pointer.new(VERSION.call).to_s
  end

  def self.validate(source)
    input = Fiddle::Pointer[source + "\0"]
    error = Fiddle::Pointer.malloc(2048)
    status = VALIDATE.call(input, error, 2048)
    raise ArgumentError, error.to_s if status != 0
    true
  end
end
