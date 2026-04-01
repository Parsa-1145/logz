
#include "logz/logger.hpp"
using namespace logz;

int main(){
    DefaultLogger& logger1 = createDefaultLogger(logz::SINCE_PROGRAM_START, "LOGGER1");
    DefaultLogger& logger2 = createDefaultLogger(logz::SINCE_PROGRAM_START, "LOGGER2");

    logger1.addFileSink("testLog.txt", logz::DEBUG);
    logger2.addFileSink("testLog.txt", logz::DEBUG);
    logger1.addConsoleSink(true, logz::DEBUG);
    logger2.addConsoleSink(true, logz::DEBUG);

    logger1.info("asd1");
    logger2.info("asd2");
}