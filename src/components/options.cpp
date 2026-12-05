module vui.material3;
import :components.options;
import vui.compose;

using namespace rstd::prelude;

namespace vui::material3::detail {
auto check_named_option(unsigned &seen, unsigned tag, ref<str> duplicate_message, source_location source) -> void {
    const auto bit = 1u << tag;
    compose::require(!(seen & bit), duplicate_message, source);
    seen |= bit;
}

auto named_call_identity(source_location source) -> compose::CallIdentity {
    rstd::hash::DefaultHasher site;
    const auto file = rstd::ffi::CStr::from_ptr(source.file_name());
    site.write(file.to_bytes());
    site.write_value(source.line());
    site.write_value(source.column());
    return compose::compiler::identity({ site.finish().to_primitive(), source });
}
}
