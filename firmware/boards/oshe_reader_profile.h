// Included inside BoardConfig by the OSHE build.
inline constexpr uint16_t OSHE_POWER_HOLD_MS = 3000;

constexpr BoardProfile OSHE_READER = {
    .board = Board::OsheReader,
    .name = "OSHE Reader",
    .inputStyle = InputStyle::DigitalButtons,
    .displayController = DisplayController::SSD1677,
    .displayWidth = 800,
    .displayHeight = 480,
    .display = {.sclk = 12, .mosi = 11, .cs = 10, .dc = 9, .rst = 48, .busy = 47, .powerEnable = PIN_UNASSIGNED},
    .displaySpiHz = 4000000,
    .sd = {12, 13, 11, 14, PIN_UNASSIGNED, false, 10000000},
    .input = {.back = PIN_UNASSIGNED, .confirm = PIN_UNASSIGNED, .left = 4, .right = 5, .up = 6, .down = 7, .power = 8,
              .powerActiveHigh = false},
    .batteryAdc = PIN_UNASSIGNED,
    .batteryChargeStatus = PIN_UNASSIGNED,
    .batteryDividerMultiplier = 1.0f,
    .usbDetect = PIN_UNASSIGNED,
    .touch = NO_TOUCH,
    .frontlight = {15, 10000, 10, true},
    .audio = NO_AUDIO,
    .leds = NO_LEDS,
    .orientation = NO_FLIP,
    .sdmmc = NO_SDMMC,
    .batteryGauge = NO_GAUGE,
    .viewableInsets = {0, 0, 0, 0},
};

static_assert(OSHE_READER.displayWidth / 8 * OSHE_READER.displayHeight == 48000);
