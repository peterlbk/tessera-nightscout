#include "nightscout.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <initializer_list>
#include <string>

namespace esphome::nightscout {

using tessera::Font;
using tessera::Tone;
namespace ui = tessera::ui;

// ---------------------------------------------------------------------------------------------------------------------
// The numbers: everything is kept in mg/dL, and written in the unit the person reads.
// ---------------------------------------------------------------------------------------------------------------------

static constexpr float MG_PER_MMOL = 18.016f;
// Nightscout's own defaults for what is urgent, in mg/dL.
static constexpr float URGENT_LOW = 54, URGENT_HIGH = 250;
// No glucose reading in mmol/L reaches 30, and none in mg/dL goes that low: a number under it is mmol/L. That reads a
// limit the person typed in either unit, and a value of the history whatever unit the sensor had then.
static float as_mg(float value) { return value < 30 ? value * MG_PER_MMOL : value; }

// Icons of Tessera's set: arrow-up, arrow-top-right, arrow-right, arrow-bottom-right, arrow-down.
static constexpr uint32_t UP = 0xF005D, UP_RIGHT = 0xF005C, RIGHT = 0xF0054, DOWN_RIGHT = 0xF0043, DOWN = 0xF0045;

// Nightscout's trend as arrows (lib/plugins/direction.js): two for a fast rise or fall, none when it cannot say.
static std::string trend_arrows(const char *direction) {
  struct Trend {
    const char *name;
    uint32_t icon;
    int count;
  };
  static const Trend TRENDS[] = {
      {"TripleUp", UP, 2},           {"DoubleUp", UP, 2},     {"SingleUp", UP, 1},
      {"FortyFiveUp", UP_RIGHT, 1},  {"Flat", RIGHT, 1},      {"FortyFiveDown", DOWN_RIGHT, 1},
      {"SingleDown", DOWN, 1},       {"DoubleDown", DOWN, 2}, {"TripleDown", DOWN, 2},
  };
  for (const Trend &t : TRENDS)
    if (strcmp(direction, t.name) == 0) {
      std::string s = ui::icon(t.icon);
      if (t.count == 2) s += ui::icon(t.icon);
      return s;
    }
  return "";
}

enum Range : uint8_t { R_IN, R_LOW, R_HIGH, R_URGENT_LOW, R_URGENT_HIGH };

// ---------------------------------------------------------------------------------------------------------------------
// The tile
// ---------------------------------------------------------------------------------------------------------------------

class GlucoseTile : public tessera::Tile, public HistoryListener {
 public:
  explicit GlucoseTile(Nightscout *plugin) : plugin_(plugin) {}
  ~GlucoseTile() override { plugin_->forget(this); }

  void create(const tessera::TileContext &c) override {
    snprintf(entity_, sizeof(entity_), "%s", c.entity ? c.entity : "");
    const char *hours = c.options["hours"] | "3";
    hours_ = std::max(1, std::min(6, atoi(hours)));
    const char *units = c.options["units"] | "sensor";
    units_ = strcmp(units, "mgdl") == 0 ? MGDL : strcmp(units, "mmol") == 0 ? MMOL : SENSOR;
    low_mg_ = as_mg(c.options["low"] | 70.0f);
    high_mg_ = as_mg(c.options["high"] | 180.0f);
    if (high_mg_ <= low_mg_) high_mg_ = low_mg_ + 10;
    old_after_ = static_cast<uint32_t>(std::max(5.0f, c.options["old_after"] | 15.0f)) * 60;
    sep_ = ui::covers("\xC2\xB7", Font::BODY) ? " \xC2\xB7 " : ", ";
    const char *mark = plugin_->text("decimal");
    decimal_ = mark && *mark ? mark[0] : '.';

    // Where things go: the reading alone on one cell; beside the chart on a wide tile; above it on a taller one.
    const int w = c.width, h = c.height;
    chart_ = (c.columns >= 2 || c.rows >= 2) && w >= ui::mm(18) && h >= ui::mm(14);
    if (!chart_) {
      bx_ = 0, by_ = 0, bw_ = w, bh_ = h;
    } else if (c.rows == 1) {
      bw_ = std::max(w * 2 / 5, ui::mm(16));
      bx_ = 0, by_ = 0, bh_ = h;
      cx_ = bw_ + ui::px(8), cy_ = 0, cw_ = w - cx_, ch_ = h;
    } else {
      const int reading = ui::line_height(Font::DIGITS) + ui::line_height(Font::BODY);
      bx_ = 0, by_ = 0, bw_ = w, bh_ = std::min(reading, h / 2);
      cx_ = 0, cy_ = bh_ + ui::px(6), cw_ = w, ch_ = h - cy_;
    }
    // A row under the chart for its span and "now", when it has the room.
    labels_ = chart_ && ch_ >= 4 * ui::line_height(Font::BODY);
    plot_h_ = labels_ ? ch_ - ui::line_height(Font::BODY) : ch_;

    if (chart_) {
      band_ = ui::block(c.parent, theme::TRACK);
      lv_obj_set_style_radius(band_, ui::px(4), 0);
      line_ = lv_line_create(c.parent);
      lv_obj_remove_flag(line_, LV_OBJ_FLAG_CLICKABLE);
      lv_obj_set_style_line_rounded(line_, true, 0);
      lv_obj_set_style_line_width(line_, ui::px(ui::large() ? 3 : 2), 0);
      lv_obj_set_pos(line_, cx_, cy_);
      lv_obj_add_flag(line_, LV_OBJ_FLAG_HIDDEN);
      dot_ = ui::block(c.parent, theme::ACCENT);
      dot_size_ = ui::px(ui::large() ? 11 : 8);
      lv_obj_set_size(dot_, dot_size_, dot_size_);
      lv_obj_set_style_radius(dot_, LV_RADIUS_CIRCLE, 0);
      lv_obj_add_flag(dot_, LV_OBJ_FLAG_HIDDEN);
      if (labels_) {
        const int y = cy_ + plot_h_;
        span_ = ui::label(c.parent, Font::BODY, theme::SUBTLE);
        lv_obj_set_pos(span_, cx_, y);
        lv_obj_set_width(span_, cw_ / 2);
        now_ = ui::label(c.parent, Font::BODY, theme::SUBTLE);
        lv_obj_set_pos(now_, cx_ + cw_ / 2, y);
        lv_obj_set_width(now_, cw_ / 2);
        lv_obj_set_style_text_align(now_, LV_TEXT_ALIGN_RIGHT, 0);
        ui::set_text(span_, tessera::format(plugin_->text("span"), hours_));
        ui::set_text(now_, plugin_->text("now"));
      }
      plugin_->listen(this);
    }
    value_ = ui::label(c.parent, Font::DIGITS, theme::INK);
    arrow_ = ui::label(c.parent, Font::ICON, theme::INK);
    line2_ = ui::label(c.parent, Font::BODY, theme::MUTED);
    lv_obj_set_style_text_align(line2_, LV_TEXT_ALIGN_CENTER, 0);
    on_theme();
  }

  void on_state(JsonObjectConst data) override {
    JsonVariantConst said = data["state"];
    const char *state = said.is<const char *>() ? said.as<const char *>() : nullptr;
    chosen_ = state != nullptr;
    has_value_ = false;
    if (chosen_) {
      char *end = nullptr;
      const float v = strtof(state, &end);
      if (end != state && std::isfinite(v) && v > 0) {
        JsonObjectConst a = data["attributes"];
        const char *unit = a["unit_of_measurement"] | "";
        sensor_mmol_ = strstr(unit, "mmol") != nullptr;
        mg_ = sensor_mmol_ ? v * MG_PER_MMOL : v;
        has_value_ = true;
        // Nightscout says the change since the reading before in mg/dL, also on a site in mmol/L.
        delta_mg_ = a["delta"].is<float>() ? a["delta"].as<float>() : NAN;
        snprintf(direction_, sizeof(direction_), "%s", a["direction"] | "");
        date_ = a["date"] | 0u;
      }
    }
    dirty_ = true;
  }

  void on_tick(uint32_t epoch) override {
    // The chart's line and the reading's age move with the minute; anything new paints at once.
    const uint32_t minute = epoch / 60;
    if (dirty_ || minute != painted_minute_) {
      dirty_ = false;
      painted_minute_ = minute;
      paint_reading(epoch);
      if (chart_) paint_chart(epoch);
    }
    // The last hours, asked again every five minutes, and soon after a new reading came.
    if (chart_ && chosen_ && entity_[0] && epoch) {
      const bool due = !asked_at_ || epoch - asked_at_ >= 300 || (date_ != asked_date_ && epoch - asked_at_ >= 30);
      if (due) {
        asked_at_ = epoch;
        asked_date_ = date_;
        const uint32_t from = epoch - static_cast<uint32_t>(hours_) * 3600 - 600;
        asked_ = plugin_->ask_history(entity_, from);
      }
    }
  }

  void on_history(const History &h) override {
    if (!asked_ || h.id != asked_ || !h.ok) return;
    n_ = std::min(h.count, History::MAX);
    for (int i = 0; i < n_; ++i) {
      t_[i] = h.at[i];
      hist_mg_[i] = as_mg(h.value[i]);
    }
    dirty_ = true;   // painted in the tile's next tick: this is the plugin's call, not the tile's
  }

  void on_theme() override {
    if (band_) lv_obj_set_style_bg_color(band_, ui::color(theme::TRACK), 0);
    if (line_) lv_obj_set_style_line_color(line_, ui::color(theme::ACCENT), 0);
    if (span_) ui::set_color(span_, theme::SUBTLE);
    if (now_) ui::set_color(now_, theme::SUBTLE);
    // Paint the reading in the new look now, not at the next tick.
    const uint32_t epoch = tessera::epoch();
    paint_reading(epoch);
    if (chart_) paint_chart(epoch);
  }

 private:
  enum Units : uint8_t { SENSOR, MGDL, MMOL };

  bool show_mmol() const { return units_ == MMOL || (units_ == SENSOR && sensor_mmol_); }

  Range range_of(float mg) const {
    if (mg < URGENT_LOW) return R_URGENT_LOW;
    if (mg < low_mg_) return R_LOW;
    if (mg > URGENT_HIGH && URGENT_HIGH > high_mg_) return R_URGENT_HIGH;
    if (mg > high_mg_) return R_HIGH;
    return R_IN;
  }
  static Tone tone_of(Range r) {
    switch (r) {
      case R_LOW:
      case R_URGENT_LOW:
      case R_URGENT_HIGH:
        return Tone::ALERT;
      case R_HIGH:
        return Tone::BUSY;
      default:
        return Tone::NORMAL;
    }
  }

  // A number in the person's unit: whole mg/dL, or mmol/L with one decimal and the screen's decimal mark.
  std::string number(float mg, bool sign) const {
    char s[16];
    if (show_mmol())
      snprintf(s, sizeof(s), sign ? "%+.1f" : "%.1f", mg / MG_PER_MMOL);
    else
      snprintf(s, sizeof(s), sign ? "%+.0f" : "%.0f", mg);
    for (char *p = s; *p; ++p)
      if (*p == '.') *p = decimal_;
    if (sign && (strcmp(s, "-0") == 0 || strcmp(s, "-0,0") == 0 || strcmp(s, "-0.0") == 0)) s[0] = '+';
    return s;
  }

  std::string age(uint32_t epoch) const {
    if (!date_ || !epoch || epoch < date_) return "";
    const uint32_t seconds = epoch - date_;
    if (seconds < 60) return plugin_->text("just_now");
    if (seconds < 3600) return tessera::format(plugin_->text("minutes_ago"), seconds / 60);
    return tessera::format(plugin_->text("hours_ago"), seconds / 3600);
  }

  // A tone, or the role itself for NORMAL: set_color follows a change of the look, which a tone that stayed NORMAL
  // would not paint again.
  static void paint_tone(lv_obj_t *label, Tone tone, theme::Role normal) {
    if (tone == Tone::NORMAL)
      ui::set_color(label, normal);
    else
      ui::set_tone(label, tone, normal);
  }

  void paint_reading(uint32_t epoch) {
    std::string big, arrows, second;
    Tone tone = Tone::NORMAL;
    const bool old = has_value_ && date_ && epoch > date_ && epoch - date_ > old_after_;
    if (!chosen_) {
      second = plugin_->text("choose_sensor");
    } else if (!has_value_) {
      big = "-";
      second = plugin_->text("no_reading");
    } else {
      big = number(mg_, false);
      if (!old) arrows = trend_arrows(direction_);
      const Range r = range_of(mg_);
      tone = tone_of(r);
      // The longest second line that fits: what the value means, the change with its unit, how old it is.
      static const char *const WORD[] = {"", "low", "high", "urgent_low", "urgent_high"};
      const std::string word = r == R_IN ? "" : plugin_->text(WORD[r]);
      const std::string unit = plugin_->text(show_mmol() ? "unit_mmol" : "unit_mgdl");
      const std::string change = std::isfinite(delta_mg_) ? number(delta_mg_, true) : "";
      const std::string when = age(epoch);
      auto join = [this](std::initializer_list<std::string> parts) {
        std::string out;
        for (const std::string &p : parts)
          if (!p.empty()) out += (out.empty() ? "" : sep_) + p;
        return out;
      };
      const std::string tries[] = {
          join({word, change.empty() ? unit : change + " " + unit, when}),
          join({word, change, when}),
          join({word, when}),
          join({word.empty() ? change : word}),
      };
      second = tries[3];
      for (const std::string &t : tries)
        if (ui::text_width(t, Font::BODY) <= bw_) {
          second = t;
          break;
        }
    }

    // The largest font the value and its arrows fit in, with the second line under it.
    const int body = ui::line_height(Font::BODY), gap = ui::px(6);
    Font face = Font::TITLE, icon = Font::ICON_SMALL;
    for (Font f : {Font::DIGITS, Font::VALUE, Font::HEADLINE, Font::TITLE}) {
      if (f == Font::DIGITS && !ui::covers(big, Font::DIGITS)) continue;
      const Font i = (f == Font::DIGITS || f == Font::VALUE) ? Font::ICON : Font::ICON_SMALL;
      const int aw = arrows.empty() ? 0 : gap + ui::text_width(arrows, i);
      face = f, icon = i;
      if (ui::text_width(big, f) + aw <= bw_ && ui::line_height(f) + body <= bh_) break;
    }
    ui::set_font(value_, face);
    ui::set_font(arrow_, icon);
    ui::set_text(value_, big);
    ui::set_text(arrow_, arrows);
    ui::set_text(line2_, second);

    const int vh = ui::line_height(face), ih = ui::line_height(icon);
    const int tw = big.empty() ? 0 : ui::text_width(big, face) + 2;
    const int aw = arrows.empty() ? 0 : ui::text_width(arrows, icon) + 2;
    const int group = tw + (aw ? gap + aw : 0);
    const int top = by_ + std::max(0, (bh_ - vh - body) / 2);
    const int x0 = bx_ + std::max(0, (bw_ - group) / 2);
    lv_obj_set_pos(value_, x0, top);
    lv_obj_set_width(value_, std::max(1, std::min(tw, bw_)));
    lv_obj_set_pos(arrow_, x0 + tw + gap, top + (vh - ih) / 2);
    lv_obj_set_width(arrow_, std::max(1, aw));
    lv_obj_set_pos(line2_, bx_, top + (big.empty() ? (vh - body) / 2 : vh));
    lv_obj_set_width(line2_, bw_);

    // An old reading is grey and loses its trend; its age then stands out in ink.
    paint_tone(value_, old ? Tone::NORMAL : tone, old ? theme::MUTED : theme::INK);
    paint_tone(arrow_, tone, theme::INK);
    paint_tone(line2_, Tone::NORMAL, old ? theme::INK : theme::MUTED);
    reading_tone_ = has_value_ ? (tone == Tone::NORMAL ? Tone::GOOD : tone) : Tone::NORMAL;
  }

  void paint_chart(uint32_t epoch) {
    if (!epoch) return;
    const uint32_t span = static_cast<uint32_t>(hours_) * 3600, start = epoch - span;
    // Home Assistant keeps the moment it heard a value, which can be well after the reading (a site that fills in
    // late): move the history so its last value lands on the reading's own time. Only when that last value is the
    // reading, so a history asked before the reading came is not moved by the wrong amount.
    int32_t shift = 0;
    if (n_ && has_value_ && date_ && date_ < t_[n_ - 1] && t_[n_ - 1] - date_ < 6 * 3600 &&
        std::fabs(hist_mg_[n_ - 1] - mg_) < 1.0f)
      shift = -static_cast<int32_t>(t_[n_ - 1] - date_);

    // The points in the window, oldest first, and the reading itself at its own time.
    static constexpr int KEEP = History::MAX + 1;
    uint32_t *at = at_;
    float *mg = mg_at_;
    int n = 0;
    for (int i = 0; i < n_ && n < KEEP - 1; ++i) {
      const uint32_t t = static_cast<uint32_t>(static_cast<int64_t>(t_[i]) + shift);
      if (t >= start && t <= epoch) at[n] = t, mg[n] = hist_mg_[i], ++n;
    }
    // The newest point is always the reading the tile shows: added after the history, or in place of its last point.
    if (has_value_ && date_ >= start && date_ <= epoch) {
      while (n && at[n - 1] + 30 >= date_) n--;
      at[n] = date_, mg[n] = mg_, ++n;
    }

    // The scale: the target range always, and every point, with a little room.
    float lo = low_mg_, hi = high_mg_;
    for (int i = 0; i < n; ++i) lo = std::min(lo, mg[i]), hi = std::max(hi, mg[i]);
    lo = std::max(0.0f, lo - 10), hi = hi + 10;
    const int inset = dot_size_ / 2 + 1;
    const int pw = std::max(1, cw_ - 2 * inset), ph = std::max(1, plot_h_ - 2 * inset);
    auto y_of = [&](float v) { return inset + static_cast<int>(std::lround((hi - v) / (hi - lo) * ph)); };
    auto x_of = [&](uint32_t t) { return inset + static_cast<int>(std::lround(double(t - start) / span * pw)); };

    const int band_top = y_of(high_mg_), band_bottom = y_of(low_mg_);
    lv_obj_set_pos(band_, cx_, cy_ + band_top);
    lv_obj_set_size(band_, cw_, std::max(1, band_bottom - band_top));

    for (int i = 0; i < n; ++i) points_[i].x = x_of(at[i]), points_[i].y = y_of(mg[i]);
    if (n >= 2) {
      lv_line_set_points(line_, points_, static_cast<uint32_t>(n));
      lv_obj_remove_flag(line_, LV_OBJ_FLAG_HIDDEN);
    } else {
      lv_obj_add_flag(line_, LV_OBJ_FLAG_HIDDEN);
    }
    // The newest point as a dot in the colour of what it means.
    if (n && has_value_ && at[n - 1] == date_) {
      lv_obj_set_pos(dot_, cx_ + static_cast<int>(points_[n - 1].x) - dot_size_ / 2,
                     cy_ + static_cast<int>(points_[n - 1].y) - dot_size_ / 2);
      ui::set_fill(dot_, reading_tone_, theme::ACCENT);
      lv_obj_remove_flag(dot_, LV_OBJ_FLAG_HIDDEN);
    } else {
      lv_obj_add_flag(dot_, LV_OBJ_FLAG_HIDDEN);
    }
  }

  Nightscout *plugin_;
  char entity_[96] = {};
  int hours_ = 3;
  Units units_ = SENSOR;
  float low_mg_ = 70, high_mg_ = 180;
  uint32_t old_after_ = 900;
  char decimal_ = '.';

  // The reading.
  bool chosen_ = false, has_value_ = false, sensor_mmol_ = false;
  float mg_ = 0, delta_mg_ = NAN;
  char direction_[24] = {};
  uint32_t date_ = 0;
  Tone reading_tone_ = Tone::NORMAL;

  // The last hours, as Home Assistant heard them.
  int n_ = 0;
  uint32_t t_[History::MAX] = {};
  float hist_mg_[History::MAX] = {};
  uint32_t asked_ = 0, asked_at_ = 0, asked_date_ = 0;

  // Where things go, kept here: LVGL reads a position as 0 until it lays out.
  bool chart_ = false, labels_ = false, dirty_ = true;
  uint32_t painted_minute_ = 0;
  int bx_ = 0, by_ = 0, bw_ = 0, bh_ = 0, cx_ = 0, cy_ = 0, cw_ = 0, ch_ = 0, plot_h_ = 0, dot_size_ = 8;
  lv_point_precise_t points_[History::MAX + 1] = {};
  uint32_t at_[History::MAX + 1] = {};
  float mg_at_[History::MAX + 1] = {};
  const char *sep_ = ", ";
  lv_obj_t *value_{}, *arrow_{}, *line2_{}, *band_{}, *line_{}, *dot_{}, *span_{}, *now_{};
};

// ---------------------------------------------------------------------------------------------------------------------
// The plugin
// ---------------------------------------------------------------------------------------------------------------------

// One answer at a time, in PSRAM on a board that has it: the tiles copy what they need.
static History *heard = nullptr;

void Nightscout::setup() {
  heard = new History();
  add_tile("glucose", [this]() { return new GlucoseTile(this); });
}

uint32_t Nightscout::ask_history(const char *entity, uint32_t from) {
  if (!from || !entity || !*entity) return 0;
  const time_t since = static_cast<time_t>(from);
  struct tm utc;
  gmtime_r(&since, &utc);
  char start[24];
  strftime(start, sizeof(start), "%Y-%m-%dT%H:%M:%SZ", &utc);
  JsonDocument request;
  request["ask"] = "history/history_during_period";
  JsonObject data = request["data"].to<JsonObject>();
  data["start_time"] = start;
  data["entity_ids"].to<JsonArray>().add(entity);
  data["minimal_response"] = true;
  data["no_attributes"] = true;
  data["significant_changes_only"] = false;
  return tessera::send(this, request.as<JsonObjectConst>());
}

void Nightscout::on_message(JsonObjectConst message) {
  if (!heard) return;
  History &h = *heard;
  h.id = message["re"] | 0u;
  h.ok = false;
  h.count = 0;
  if (!h.id) return;
  if (message["ok"] | false) {
    JsonArrayConst values = message["result"]["values"].as<JsonArrayConst>();
    JsonArrayConst times = message["result"]["times"].as<JsonArrayConst>();
    const int n = static_cast<int>(std::min(values.size(), times.size()));
    // The newest ones when there are more than fit.
    for (int i = std::max(0, n - History::MAX); i < n; ++i) {
      JsonVariantConst v = values[i], t = times[i];
      if (!v.is<float>() || !t.is<double>()) continue;   // a value that was no number: a gap
      const float value = v.as<float>();
      const double at = t.as<double>();
      if (!std::isfinite(value) || value <= 0 || at <= 0) continue;
      h.at[h.count] = static_cast<uint32_t>(at);
      h.value[h.count] = value;
      ++h.count;
    }
    h.ok = true;
  }
  for (HistoryListener *l : listeners_)
    if (l) l->on_history(h);
}

void Nightscout::listen(HistoryListener *listener) {
  for (auto *l : listeners_)
    if (l == listener) return;
  for (auto &l : listeners_)
    if (!l) {
      l = listener;
      return;
    }
}

void Nightscout::forget(HistoryListener *listener) {
  for (auto &l : listeners_)
    if (l == listener) l = nullptr;
}

}  // namespace esphome::nightscout
