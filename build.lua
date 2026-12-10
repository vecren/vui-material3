local target = lito.target({ kind = "lib", name = "vui-material3" })
local environment = lito.target_preprocessor_environment(target)
local enabled = false
for _, definition in ipairs(environment.definitions) do
  if definition == "LITO_FEAT_L10N=1" then
    enabled = true
    break
  end
end
if not enabled then return end

local generator = lito.host_tool(target, "vui-tools", "vui-arb")

local generated = lito.run({
  tool = generator,
  cwd = ".",
  args = { "vui.material3.l10n.controls", "vui::material3::l10n", "@OUTPUT:1@", "@INPUT:1@", "@INPUT:2@" },
  inputs = { "l10n/controls_en.arb", "l10n/controls_zh-Hans.arb" },
  outputs = { "src/l10n/controls.cppm" },
})

lito.target_add_generated_source(target, generated.outputs[1])
