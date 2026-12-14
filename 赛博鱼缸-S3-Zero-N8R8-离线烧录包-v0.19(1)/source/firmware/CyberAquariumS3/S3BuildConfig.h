#pragma once
// Both supported S3 builds use Quad Flash and Octal PSRAM.
#if !defined(CONFIG_IDF_TARGET_ESP32S3)
#error "Select ESP32S3 Dev Module (regular), not ESP32-C3."
#endif
#if defined(CONFIG_ESPTOOLPY_OCT_FLASH) || defined(CONFIG_ESPTOOLPY_FLASHMODE_OPI)
#error "Wrong Flash mode: select QIO 80MHz Flash and OPI PSRAM on the regular ESP32S3 Dev Module."
#endif
#if !defined(BOARD_HAS_PSRAM) || !defined(CONFIG_SPIRAM_MODE_OCT)
#error "Select PSRAM > OPI PSRAM."
#endif
#if !defined(ARDUINO_USB_MODE) || ARDUINO_USB_MODE != 1
#error "Select USB Mode > Hardware CDC and JTAG."
#endif
#if !defined(ARDUINO_USB_CDC_ON_BOOT) || ARDUINO_USB_CDC_ON_BOOT != 1
#error "Select USB CDC On Boot > Enabled, so startup diagnostics are available."
#endif
#if !defined(F_CPU) || F_CPU != 240000000L
#error "Select CPU Frequency > 240MHz."
#endif
namespace s3BuildConfig {
constexpr bool contains(const char *text,const char *key){
 for(unsigned i=0;text[i];++i){unsigned j=0;while(key[j]&&text[i+j]&&text[i+j]==key[j])++j;if(!key[j])return true;}
 return false;
}
constexpr bool hasOption(const char *text,const char *key){
 for(unsigned i=0;text[i];++i){
  if(i&&text[i-1]!=':'&&text[i-1]!=',')continue;
  unsigned j=0;
  while(key[j]&&text[i+j]&&text[i+j]==key[j])++j;
  if(!key[j]&&(text[i+j]=='\0'||text[i+j]==','))return true;
 }
 return false;
}
static_assert(!contains(ARDUINO_FQBN,"esp32s3-octal"),"Choose regular ESP32S3 Dev Module, not ESP32S3 Dev Module Octal (WROOM2).");
static_assert(hasOption(ARDUINO_FQBN,"PartitionScheme=custom"),"Select Partition Scheme > Custom to load this sketch's partitions.csv.");
static_assert(hasOption(ARDUINO_FQBN,"FlashMode=qio"),"Select Flash Mode > QIO 80MHz.");
#if defined(AQUARIUM_S3_N16R8)
static_assert(hasOption(ARDUINO_FQBN,"FlashSize=16M"),"Set Flash Size to 16MB (128Mb) for N16R8.");
#else
static_assert(hasOption(ARDUINO_FQBN,"FlashSize=8M"),"Set Flash Size to 8MB (64Mb) for N8R8.");
#endif
}
