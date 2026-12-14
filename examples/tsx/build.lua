local target = lito.target({ kind = "bin", name = "vui-material3-tsx" })
local components = lito.plugin_outputs(target, "vui-material3", "vui-compose-plugin", "components")
local generated = lito.run({
  tool = lito.host_tool(target, "vui-js-bindgen", "vui-js-bindgen"),
  cwd = ".",
  inputs = { components },
  outputs = { "bindings.cppm", "material3.d.ts" },
  args = {
    "@INPUT:1@", "@OUTPUT:1@", "@OUTPUT:2@",
    "example.material3", "example::material3", "vui/material3",
    "--component", "vui::material3::button", "Button", "label,on_click=onClick,enabled,variant,size",
    "--component", "vui::material3::linear_wavy_progress_indicator", "LinearWavyProgressIndicator", "progress,extent,label",
  },
})
lito.target_add_generated_source(target, generated.outputs[1])
lito.target_add_metadata(target, generated.outputs[2])
