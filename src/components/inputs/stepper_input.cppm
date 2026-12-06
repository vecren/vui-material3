export module vui.material3:components.inputs.stepper_input;
import :styles.theme;

using namespace rstd::prelude;

export namespace vui::material3 {
struct [[pmacro::derive("rstd::Clone")]] StepperInputOptions {
    i64 minimum { i64::MIN }, maximum { i64::MAX }, step { 1 };
    Scalar value_width { 64 }, height { 32 };
    bool enabled { true };
    String increase_label, decrease_label;
};

[[vui::compose]]
auto stepper_input(i64 value, String label, compose::Action<void(i64)> on_changed,
                   StepperInputOptions options = {}, source_location source = source_location::current()) -> Element;
}
