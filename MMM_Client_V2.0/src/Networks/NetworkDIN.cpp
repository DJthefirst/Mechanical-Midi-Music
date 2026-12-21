#include "NetworkDIN.h"

#ifdef CFG_MMM_NETWORK_DIN

#if defined(ARDUINO_ARCH_ESP32)
    #include <driver/gpio.h>
#endif

namespace {
constexpr unsigned long midiBaud = 31250;

#if defined(CFG_MMM_NETWORK_DIN_RX_PIN) && defined(CFG_MMM_NETWORK_DIN_TX_PIN)
constexpr int rxPin = CFG_MMM_NETWORK_DIN_RX_PIN;
constexpr int txPin = CFG_MMM_NETWORK_DIN_TX_PIN;
#elif defined(ARDUINO_TEENSY41) && !defined(CFG_MMM_NETWORK_DIN_RX_PIN) && !defined(CFG_MMM_NETWORK_DIN_TX_PIN)
constexpr int rxPin = 0;
constexpr int txPin = 1;
#else
    #error "Set both CFG_MMM_NETWORK_DIN_RX_PIN and CFG_MMM_NETWORK_DIN_TX_PIN"
#endif

static_assert(rxPin >= 0 && txPin >= 0 && rxPin != txPin, "DIN RX and TX must be distinct GPIOs");

#if defined(ARDUINO_ARCH_ESP32)
static_assert(GPIO_IS_VALID_GPIO(rxPin) && GPIO_IS_VALID_OUTPUT_GPIO(txPin),
              "DIN RX must be an input-capable GPIO and TX must be an output-capable GPIO");
constexpr auto& dinSerial = Serial1; // UART0 is reserved for host serial.
#elif defined(ARDUINO_TEENSY41)
// Match both pins to the same hardware UART before configuring its pin mux.
constexpr auto* dinUartForPins(int rx, int tx) {
    if ((rx == 0 || rx == 52) && (tx == 1 || tx == 53)) return &Serial1;
    if (rx == 7 && tx == 8) return &Serial2;
    if (rx == 15 && tx == 14) return &Serial3;
    if (rx == 16 && tx == 17) return &Serial4;
    if ((rx == 21 || rx == 46) && (tx == 20 || tx == 47)) return &Serial5;
    if (rx == 25 && tx == 24) return &Serial6;
    if (rx == 28 && tx == 29) return &Serial7;
    if ((rx == 34 || rx == 48) && tx == 35) return &Serial8;
    return static_cast<HardwareSerialIMXRT*>(nullptr);
}
constexpr auto* dinUart = dinUartForPins(rxPin, txPin);
static_assert(dinUart != nullptr, "DIN RX and TX must belong to the same Teensy 4.1 hardware UART");
constexpr auto& dinSerial = *dinUart;
#else
    #error "DIN MIDI requires an ESP32 or Teensy 4.1"
#endif
}

void NetworkDIN::begin() {
#if defined(ARDUINO_ARCH_ESP32)
    dinSerial.begin(midiBaud, SERIAL_8N1, rxPin, txPin);
#elif defined(ARDUINO_TEENSY41)
    dinSerial.setRX(rxPin);
    dinSerial.setTX(txPin);
    dinSerial.begin(midiBaud, SERIAL_8N1);
#endif
}

void NetworkDIN::sendMessage(const MidiMessage& message) {
    if (message.isValid() && message.length <= message.buffer.size()) {
        dinSerial.write(message.buffer.data(), message.length);
    }
}

std::optional<MidiMessage> NetworkDIN::readMessage() {
    return m_parser.read(dinSerial);
}

#endif