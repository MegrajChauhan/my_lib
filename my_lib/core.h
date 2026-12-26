#ifndef __CORE__
#define __CORE__

#ifdef DEBUG
#define CORE_SETUP(rate) Serial.begin((rate))
#define CORE_PRINTLN(msg) Serial.println((msg))
#define CORE_PRINTF(msg, ...) Serial.printf((msg), ##__VA_ARGS__)
#define CORE_PRINT(msg) Serial.print((msg))
#define CORE_AVAILABLE() Serial.available()
#define CORE_READ_B() Serial.read()
#define CORE_READ_BYTES(buf, len) Serial.readBytes((buf), (len))
#define CORE_READ_INT() Serial.parseInt()
#define CORE_READ_FLOAT() Serial.parseFloat()
#define CORE_READ_UNTIL(_b, buf, len) Serial.readBytesUntil((_b), (buf), (len))
#define CORE_READ_STR() Serial.readString()
#else
#define CORE_SETUP(rate) 
#define CORE_PRINTLN(msg)
#define CORE_PRINTF(msg, ...)
#define CORE_PRINT(msg)
#define CORE_AVAILABLE()
#define CORE_READ_B()
#define CORE_READ_BYTES(buf, len)
#define CORE_READ_INT()
#define CORE_READ_FLOAT()
#define CORE_READ_UNTIL(_b, buf, len)
#define CORE_READ_STR()
#endif

#endif
