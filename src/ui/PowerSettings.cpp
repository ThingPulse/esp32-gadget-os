#include "ui/PowerSettings.h"
#include "ui/UiNav.h"
#include "ui/UiSessionState.h"
#include "ui/I18n.h"
#include "hal/BatteryReading.h"
#include "hal/PowerSaving.h"
#include "hal/ChargerStatus.h"
#include "hal/UsbReconnect.h"
#include <cstdio>
#include <string>

namespace {
struct Context {
    lv_obj_t *screen, *parent, *summary, *power, *details, *enabled, *dim, *sleep, *brightness, *feedback;
    lv_timer_t *timer = nullptr;
};
constexpr uint32_t dimTimes[] = {15, 30, 60, 120, 300, 600, 1800, 3600};
constexpr uint32_t sleepTimes[] = {0, 30, 60, 300, 600, 1800, 3600};
constexpr unsigned brightnessValues[] = {5, 10, 20, 30, 50};
lv_obj_t *text(lv_obj_t *parent, const char *value, bool heading = false)
{
    auto *label = lv_label_create(parent);
    lv_obj_set_width(label, lv_pct(100));
    lv_label_set_long_mode(label, LV_LABEL_LONG_WRAP);
    lv_label_set_text(label, i18n::tr(value));
    lv_obj_set_style_text_color(label, lv_color_hex(heading ? 0xffffff : 0xb7bdd7), 0);
    return label;
}
void refresh(Context *ctx)
{
    const auto power = charger::read();
    if (power.valid) {
        std::string status = i18n::tr(power.usb_power ? "USB-C power connected" : "No usable USB-C power");
        status += "\n";
        status += i18n::tr(power.charging ? "Battery charging" : power.complete ? "Charging complete" : "Battery not charging");
        status += "\n";
        status += i18n::tr(power.qon_reset_enabled ? "QON reset with USB enabled: hold up to 12 seconds." : "QON reset with USB is not enabled.");
        status += "\n";
        status += i18n::tr("Current, capacity, temperature and remaining runtime are not measured.");
        lv_label_set_text(ctx->power, status.c_str());
    } else lv_label_set_text(ctx->power, i18n::tr("USB power and charging status are unavailable. Current, capacity, temperature and remaining runtime are not measured."));
#if defined(ARDUINO) && defined(COLOR_KIT_PRO_V3)
    char charger_raw[256];
    const auto usb=usb_reconnect_diagnostics();
    std::snprintf(charger_raw,sizeof(charger_raw),
                  "\nCharger: reads=%X ID=%02X R08=%02X R0A=%02X R07=%02X\nConfig: reads=%X R00=%02X R01=%02X\nUSB gate: off=%u detach=%lu attach=%lu host=%u PHY=%08lX",
                  power.read_mask,power.identity,power.status,power.input,power.control,
                  power.config_read_mask,power.input_control,power.charge_control,
                  usb.held_off,(unsigned long)usb.detached,(unsigned long)usb.completed,usb.host_active,(unsigned long)usb.phy_config);
    std::string power_text=lv_label_get_text(ctx->power);
    power_text+=charger_raw;
    lv_label_set_text(ctx->power,power_text.c_str());
#endif
    auto d = battery::read_details();
    char value[256];
    const char *source = d.gauge ? "MAX17048 fuel gauge" : "Voltage divider (estimated level)";
#if !defined(ARDUINO)
    source = "Desktop simulator: no battery sensor";
#endif
    if (d.reading.valid)
        std::snprintf(value, sizeof(value), "%s\n%.1f%%  /  %.3f V", i18n::tr(source), d.reading.percent, d.reading.voltage);
    else std::snprintf(value, sizeof(value), "%s\n%s", i18n::tr(source), i18n::tr("Battery reading unavailable"));
    lv_label_set_text(ctx->summary, value);
    if (!d.gauge) {
        if (d.diagnostics_valid) {
            std::snprintf(value, sizeof(value), "%s: %.3f V\n%s", i18n::tr("Divider output"), d.divider_voltage,
                          i18n::tr("Voltage-based level varies with load and charging."));
            lv_label_set_text(ctx->details, value);
        } else lv_label_set_text(ctx->details, i18n::tr("No additional battery measurements available."));
        return;
    }
    std::string info;
    auto line = [&](const char *name, const char *v) { info += i18n::tr(name); info += ": "; info += v; info += '\n'; };
    info += i18n::tr("Raw gauge registers: address / separate / burst"); info += '\n';
    for (unsigned i = 0; i < 10; ++i) {
        char separate[12], burst[12];
        if (d.raw_valid & (1U << i)) std::snprintf(separate, sizeof(separate), "%04X", d.raw[i]);
        else std::snprintf(separate, sizeof(separate), "ERR");
        if (d.burst_valid & (1U << i)) std::snprintf(burst, sizeof(burst), "%04X", d.burst[i]);
        else std::snprintf(burst, sizeof(burst), "ERR");
        std::snprintf(value, sizeof(value), "%02X: %s / %s\n", battery::gauge_registers[i], separate, burst);
        info += value;
    }
    if (d.raw_valid & 2) {
        std::snprintf(value, sizeof(value), "%.3f%%", d.raw[1] / 256.0f);
        line("Uncapped gauge level", value);
    }
    info += i18n::tr("Separate and burst reads are sequential; changing values may differ."); info += '\n';
    if (!d.diagnostics_valid) {
        info += i18n::tr("Gauge details unavailable");
        lv_label_set_text(ctx->details, info.c_str()); return;
    }
    if ((d.version & 0xfff0) != 0x0010) {
        info += i18n::tr("Unexpected gauge version: readings may be unreliable."); info += '\n';
    }
    if (d.reading.valid) std::snprintf(value, sizeof(value), "%+.2f %%/h", d.rate);
    else std::snprintf(value, sizeof(value), "%s", i18n::tr("Unavailable"));
    line("Estimated level change", value);
    line("Gauge hibernating", i18n::tr(d.mode & 0x1000 ? "Yes" : "No"));
    std::snprintf(value, sizeof(value), "%.2f %%/h / %.2f mV", (d.hibernate >> 8) * .208, (d.hibernate & 255) * 1.25);
    line("Hibernate thresholds", value);
    line("Gauge alert active", i18n::tr(d.config & 0x20 ? "Yes" : "No"));
    std::snprintf(value, sizeof(value), "%u%%", 32 - (d.config & 31)); line("Low-level alert threshold", value);
    std::snprintf(value, sizeof(value), "%.2f / %.2f V", (d.voltage_alert >> 8) * .02, (d.voltage_alert & 255) * .02);
    line("Voltage alert limits", value);
    std::snprintf(value, sizeof(value), "%.2f V", (d.reset_id >> 9) * .04); line("Gauge reset threshold", value);
    std::snprintf(value, sizeof(value), "0x%04X / %u", d.version, d.reset_id & 255); line("Gauge version / ID", value);
    std::string alerts;
    const char *names[] = {"Gauge reset", "High voltage", "Low voltage", "Voltage reset", "Low level", "Level changed"};
    for (unsigned i = 0; i < 6; ++i) if (d.status & (0x100U << i)) {
        if (!alerts.empty()) alerts += ", "; alerts += i18n::tr(names[i]);
    }
    line("Recorded gauge alerts", alerts.empty() ? i18n::tr("None") : alerts.c_str());
    info += i18n::tr("Level change is an estimate, not a charger-status or current measurement. Recorded alerts may describe earlier events.");
    lv_label_set_text(ctx->details, info.c_str());
}
void changed(lv_event_t *event)
{
    auto *c = static_cast<Context *>(lv_event_get_user_data(event));
    power_saving::Preferences p;
    p.enabled = lv_obj_has_state(c->enabled, LV_STATE_CHECKED);
    p.dim_seconds = dimTimes[lv_dropdown_get_selected(c->dim)];
    p.sleep_seconds = sleepTimes[lv_dropdown_get_selected(c->sleep)];
    p.dim_percent = brightnessValues[lv_dropdown_get_selected(c->brightness)];
    lv_label_set_text(c->feedback, i18n::tr(power_saving::save(p) ? "Saved" : "Could not save settings"));
}
template <typename T, size_t N>
lv_obj_t *choice(lv_obj_t *content, const char *name, const char *options, const T (&values)[N], T selected, Context *c)
{
    text(content, name, true);
    auto *dropdown = lv_dropdown_create(content);
    lv_obj_set_width(dropdown, lv_pct(100)); lv_dropdown_set_options(dropdown, i18n::tr(options));
    for (size_t i = 0; i < N; ++i) if (values[i] == selected) lv_dropdown_set_selected(dropdown, i);
    lv_obj_add_event_cb(dropdown, changed, LV_EVENT_VALUE_CHANGED, c);
    return dropdown;
}
}
void open_power_settings(lv_obj_t *parent)
{
    auto *c = new Context{};
    c->parent = parent; c->screen = lv_obj_create(nullptr);
    lv_obj_set_style_bg_color(c->screen, lv_color_hex(0x1e2030), 0);
    lv_obj_set_style_pad_all(c->screen, 0, 0); lv_obj_set_style_border_width(c->screen, 0, 0);
    auto *back = lv_button_create(c->screen); lv_obj_set_size(back, 44, 40); lv_obj_set_pos(back, 2, 2);
    auto *arrow = lv_label_create(back); lv_label_set_text(arrow, LV_SYMBOL_LEFT); lv_obj_center(arrow);
    lv_obj_add_event_cb(back, [](lv_event_t *e) {
        auto *c = static_cast<Context *>(lv_event_get_user_data(e));
        UiSessionState::set_route("settings"); ui_load_screen(c->parent, true);
    }, LV_EVENT_CLICKED, c);
    auto *title = lv_label_create(c->screen); lv_label_set_text(title, i18n::tr("Power Management"));
    lv_obj_set_style_text_color(title, lv_color_white(), 0); lv_obj_align(title, LV_ALIGN_TOP_MID, 12, 12);
    auto *content = lv_obj_create(c->screen); lv_obj_set_pos(content, 0, 44);
    lv_obj_set_size(content, lv_pct(100), lv_display_get_vertical_resolution(nullptr) - 44);
    lv_obj_set_style_bg_opa(content, LV_OPA_TRANSP, 0); lv_obj_set_style_border_width(content, 0, 0);
    lv_obj_set_style_pad_all(content, 14, 0); lv_obj_set_style_pad_row(content, 12, 0);
    lv_obj_set_flex_flow(content, LV_FLEX_FLOW_COLUMN);
    text(content, "Battery", true); c->summary = text(content, "");
    c->power = text(content, "USB power and charging status are unavailable. Current, capacity, temperature and remaining runtime are not measured.");
    text(content, "Power saving", true);
    c->enabled = lv_switch_create(content);
    const auto &p = power_saving::preferences();
    if (p.enabled) lv_obj_add_state(c->enabled, LV_STATE_CHECKED);
    lv_obj_add_event_cb(c->enabled, changed, LV_EVENT_VALUE_CHANGED, c);
    c->dim = choice(content, "Dim after inactivity", "15 seconds\n30 seconds\n1 minute\n2 minutes\n5 minutes\n10 minutes\n30 minutes\n1 hour", dimTimes, p.dim_seconds, c);
    c->brightness = choice(content, "Dimmed brightness", "5%\n10%\n20%\n30%\n50%", brightnessValues, p.dim_percent, c);
    c->sleep = choice(content, "Sleep after dimming", "Never\n30 seconds\n1 minute\n5 minutes\n10 minutes\n30 minutes\n1 hour", sleepTimes, p.sleep_seconds, c);
    text(content, "Touch restores brightness. Sleep closes apps and disconnects Wi-Fi. Timers apply on USB power too.");
#if defined(ARDUINO) && defined(COLOR_KIT_PRO)
    text(content, "Pull the power switch down to wake from deep sleep.");
#elif defined(ARDUINO)
    text(content, "Use Reset or turn power off and on to wake from deep sleep. Touch will not wake the device.");
#else
    text(content, "The desktop simulator does not enter deep sleep.");
#endif
    c->feedback = text(content, "Changes are saved automatically");
    text(content, "Battery details", true); c->details = text(content, "");
    refresh(c);
    c->timer = lv_timer_create([](lv_timer_t *t) {
        auto *c = static_cast<Context *>(lv_timer_get_user_data(t));
        if (lv_screen_active() == c->screen) refresh(c);
    }, 5000, c);
    lv_obj_add_event_cb(c->screen, [](lv_event_t *e) {
        auto *c = static_cast<Context *>(lv_event_get_user_data(e));
        lv_timer_delete(c->timer); delete c;
    }, LV_EVENT_DELETE, c);
    UiSessionState::set_route("settings_power");
    ui_load_screen(c->screen, false);
}
