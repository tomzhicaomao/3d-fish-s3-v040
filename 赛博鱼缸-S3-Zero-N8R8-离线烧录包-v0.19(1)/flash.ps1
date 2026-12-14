param([switch]$SelfTest, [switch]$PlanOnly, [string]$Port)
$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
$config = Get-Content -LiteralPath (Join-Path $root 'package.json') -Raw -Encoding UTF8 | ConvertFrom-Json
$tool = Join-Path $root 'tools/esptool.exe'
$flashMB = [int]$config.flash_mib
$chip = $config.chip
if (!$chip) { $chip = 'esp32s3' }
$hotspotPrefix = $config.hotspot_prefix
if (!$hotspotPrefix) { $hotspotPrefix = 'CyberFishS3' }

function Assert-Package {
    $c3 = $chip -eq 'esp32c3' -and $flashMB -eq 4
    $s3 = $chip -eq 'esp32s3' -and $flashMB -in 8,16
    if (!$c3 -and !$s3) { throw '烧录包的芯片和 Flash 容量组合无效。' }
    $expectedOffsets = @('0x0', '0x8000', '0xe000', '0x10000')
    $expectedPaths = @('firmware/bootloader.bin', 'firmware/partitions.bin', 'firmware/boot_app0.bin', 'firmware/app.bin')
    if ($config.segments.Count -ne $expectedOffsets.Count) { throw '烧录包的固件文件列表不完整。' }
    for ($i = 0; $i -lt $expectedOffsets.Count; $i++) {
        if ($config.segments[$i].offset -ne $expectedOffsets[$i] -or $config.segments[$i].path -ne $expectedPaths[$i]) {
            throw '烧录包的写入地址无效。'
        }
    }
    $hasher = [Security.Cryptography.SHA256]::Create()
    try {
        foreach ($expectedPath in @($expectedPaths) + 'tools/esptool.exe') {
            $entry = $config.files | Where-Object path -eq $expectedPath | Select-Object -First 1
            $path = Join-Path $root $expectedPath
            if (!$entry -or !(Test-Path -LiteralPath $path -PathType Leaf)) {
                throw ('缺少文件或校验值：' + $expectedPath + '。请完整解压后再运行。')
            }
            $stream = [IO.File]::OpenRead($path)
            try { $hash = [BitConverter]::ToString($hasher.ComputeHash($stream)).Replace('-','') }
            finally { $stream.Dispose() }
            if ($hash -ne $entry.sha256) { throw ('文件校验失败：' + $expectedPath + '。请重新获取完整烧录包。') }
        }
    } finally { $hasher.Dispose() }
    $app = Get-Item -LiteralPath (Join-Path $root $expectedPaths[3])
    $slotSize = if ($c3) { 0x3e0000 } else { 0x3b0000 }
    if ($app.Length -gt $slotSize) { throw ('程序超出双 OTA 应用分区容量（上限 ' + $slotSize + ' 字节）。') }
}

function Get-WriteArguments([string]$SelectedPort) {
    $arguments = @('--chip', $chip, '--port', $SelectedPort, '--baud', '460800',
        '--before', 'default-reset', '--after', 'hard-reset',
        'write-flash', '--flash-mode', 'keep', '--flash-freq', 'keep',
        '--flash-size', 'keep')
    foreach ($segment in $config.segments) {
        $arguments += @($segment.offset, (Join-Path $root $segment.path))
    }
    return $arguments
}

try {
    Assert-Package
    if ($SelfTest) {
        & $tool version
        if ($LASTEXITCODE -ne 0) { throw '烧录工具无法运行。' }
        Write-Output "PASS: 文件哈希、${flashMB}MB 板型配置、固件地址和烧录工具检查通过。未访问串口。"
        exit 0
    }
    if ($PlanOnly) {
        if ($Port -notmatch '^COM[1-9][0-9]*$') { throw 'PlanOnly需要有效格式的-Port，例如COM99。' }
        [pscustomobject]@{ tool = 'tools/esptool.exe'; board = $config.board; flash_mib = $flashMB; arguments = @(Get-WriteArguments $Port); serial_access = $false; upload_performed = $false } | ConvertTo-Json -Depth 4
        exit 0
    }

    Write-Host ''
    Write-Host ('Crane 赛博鱼缸 · 离线安装 · ' + $config.version) -ForegroundColor Cyan
    Write-Host ("目标主板：{0}（{1}MB Flash）" -f $config.board,$flashMB)
    Write-Host $config.usb_hint
    Write-Host ''
    $ports = @([IO.Ports.SerialPort]::GetPortNames() | Sort-Object)
    if (!$ports.Count) { throw '未找到串口。请检查USB数据线；按住BOOT，按一下RESET，再松开BOOT，重新打开本工具。' }
    $devices = @()
    try { $devices = @(Get-CimInstance Win32_PnPEntity -Filter "Name LIKE '%(COM%'" -ErrorAction Stop) } catch { }
    for ($i = 0; $i -lt $ports.Count; $i++) {
        $label = $ports[$i]
        $device = $devices | Where-Object { $_.Name -match ('\(' + [regex]::Escape($ports[$i]) + '\)') } | Select-Object -First 1
        if ($device) { $label = $device.Name }
        Write-Host ('  [{0}] {1}' -f ($i + 1), $label)
    }
    Write-Host '不知道选哪个时，拔掉开发板观察哪个端口消失，再插回后重新打开工具。'
    $selection = Read-Host '输入开发板对应的序号（输入Q退出）'
    if ($selection -match '^[Qq]$') { exit 0 }
    $number = 0
    if (![int]::TryParse($selection, [ref]$number) -or $number -lt 1 -or $number -gt $ports.Count) { throw '序号无效，未连接或写入设备。请重新打开工具。' }
    $selectedPort = $ports[$number - 1]
    Write-Host ''
    Write-Host ("将更新 {0} 上的引导程序、分区表和鱼缸固件，保留 NVS 设置区。" -f $selectedPort) -ForegroundColor Yellow
    Write-Host '请确认选中了鱼缸开发板，烧录时不要拔线。'
    if ((Read-Host '输入Y继续，其他输入取消') -notmatch '^[Yy]$') { Write-Host '已取消。'; exit 0 }

    $logDirectory = Join-Path $root 'logs'
    New-Item -ItemType Directory -Force -Path $logDirectory | Out-Null
    $stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
    $probeLog = Join-Path $logDirectory ($stamp + '-check.txt')
    Write-Host '正在检查芯片和Flash容量……'
    $oldPreference = $ErrorActionPreference
    $ErrorActionPreference = 'Continue'
    $probe = @(& $tool --chip $chip --port $selectedPort --after no-reset flash-id 2>&1)
    $probeExit = $LASTEXITCODE
    $ErrorActionPreference = $oldPreference
    $probe | Out-File -LiteralPath $probeLog -Encoding utf8
    if ($probeExit -ne 0) { throw ("无法连接 $chip。请检查端口占用、接线或进入下载模式。检查日志：" + $probeLog) }
    $probeText = $probe -join "`n"
    if ($probeText -notmatch ('Detected flash size:\s*{0}\s*MB\b' -f $flashMB)) {
        throw ("没有识别到本包要求的 ${flashMB}MB Flash，已停止。检查日志：" + $probeLog)
    }

    $writeLog = Join-Path $logDirectory ($stamp + '-flash.txt')
    Write-Host '检查通过，开始烧录。此过程会显示进度，请等待完成……' -ForegroundColor Cyan
    $arguments = @(Get-WriteArguments $selectedPort)
    $ErrorActionPreference = 'Continue'
    & $tool @arguments 2>&1 | Tee-Object -FilePath $writeLog
    $writeExit = $LASTEXITCODE
    $ErrorActionPreference = $oldPreference
    if ($writeExit -ne 0) { throw ('烧录未成功，请保留日志排查。日志：' + $writeLog) }
    Write-Host ''
    Write-Host '烧录完成！如未自动启动，松开BOOT后按一下RESET。' -ForegroundColor Green
    Write-Host '屏幕会显示Wi-Fi、密码和IP，15秒后进入场景。'
    Write-Host ('手机连接 {0}-XXXX，密码12345678，浏览器打开屏幕显示的IP。' -f $hotspotPrefix)
    Write-Host '默认地址：http://192.168.4.1/ 。该热点没有互联网，请选择仍然连接。'
    Write-Host ('烧录日志：' + $writeLog)
    exit 0
} catch {
    Write-Host ''
    Write-Host ('未完成：' + $_.Exception.Message) -ForegroundColor Red
    Write-Host '如果写入过程中失败，请不要将设备视为已安装成功；排查后可重新烧录。'
    exit 1
}
