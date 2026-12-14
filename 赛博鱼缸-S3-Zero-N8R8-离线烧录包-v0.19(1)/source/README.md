# 赛博鱼缸 Arduino 源码

此目录是 0.19-s3 的 Arduino 工程。从本包解压后打开
`firmware/CyberAquariumS3/CyberAquariumS3.ino`。保留 `firmware` 下的相对目录和同目录 `partitions.csv`，共享实现位于 `firmware/CyberAquariumC3/`。

## 配置

- 开发板包为 Espressif Systems 的 esp32。编译验证环境为 4.0.0-cn。
- 安装 Adafruit GFX Library 2.0.0、Adafruit ST7735 and ST7789 Library 1.12.0、Adafruit BusIO 1.17.4。
- Arduino IDE 选择普通 ESP32S3 Dev Module、8 MB Flash、Custom 分区、USB CDC On Boot Enabled。
- S3 选择 CPU 240 MHz、QIO 80 MHz Flash、OPI PSRAM 和 Hardware CDC and JTAG USB 模式。
- 上传自己的程序时，全片擦除设为 Disabled。接线见烧录包根目录的接线图。

## 编译

在 `source` 目录打开终端，可以使用 Arduino CLI 编译：

```powershell
arduino-cli compile --fqbn "esp32:esp32:esp32s3:CPUFreq=240,FlashSize=8M,FlashMode=qio,PartitionScheme=custom,PSRAM=opi,USBMode=hwcdc,CDCOnBoot=cdc" --build-property "upload.maximum_size=8126464" "firmware/CyberAquariumS3"
```

Windows 也可运行 `powershell -ExecutionPolicy Bypass -File tools/build-firmware-s3.ps1`。它只编译，并把产物放到源码目录下的 `firmware/releases/`。

控制台页面的可编辑内容在 `firmware/CyberAquariumC3/WebPage.h`。修改网页后运行
`python tools/build-control-page.py` 重建压缩头文件。编译当前源码时已包含生成好的场景和网页数据。

包根目录的 `firmware/app.bin` 是供一键烧录的发布固件。Arduino 编译会另生成产物。
素材署名见包根目录 `third-party/earth-moon-attribution.md`。
