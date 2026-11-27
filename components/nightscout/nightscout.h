#pragma once
#include "esphome/core/component.h"
#include "esphome/components/smart_display/plugin_api.h"

namespace esphome::nightscout {

// The last hours of a glucose sensor as Home Assistant's recorder keeps them: each value as the sensor said it, with the moment Home
// Assistant saw it, oldest first. A value that was no number ("unavailable") is left out.
struct History : public tessera::InPsram {
  static constexpr int MAX = 160;
  uint32_t id = 0;   // the question it answers (Nightscout::ask_history)
  bool ok = false;
  int count = 0;
  uint32_t at[MAX] = {};
  float value[MAX] = {};   // as the sensor says it: mg/dL or mmol/L
};

// Who hears the history when it comes: the tiles that draw it.
class HistoryListener {
 public:
  virtual void on_history(const History &history) = 0;
};

// The plugin: an ESPHome component and a tessera::Plugin. It registers the tile, and asks Home Assistant for a
// sensor's last hours on behalf of the tiles.
class Nightscout : public Component, public tessera::Plugin {
 public:
  void setup() override;
  float get_setup_priority() const override { return setup_priority::DATA; }
  void on_message(JsonObjectConst message) override;
  // Asks for what the sensor said since `from` (seconds since 1970); 0 when it could not be asked. The answer reaches
  // every listener with this number.
  uint32_t ask_history(const char *entity, uint32_t from);
  void listen(HistoryListener *listener);
  void forget(HistoryListener *listener);

 private:
  HistoryListener *listeners_[16] = {};
};

}  // namespace esphome::nightscout
