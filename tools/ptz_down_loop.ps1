param(
    [string]$CameraBaseUrl = "http://192.168.6.100",
    [string]$Direction = "d",
    [int]$IntervalSeconds = 1,
    [int]$ChannelId = 1,
    [int]$Speed = 69,
    [string]$Secret = $env:SMART_HOME_CAMERA_SECRET
)

$ErrorActionPreference = "Stop"

if ([string]::IsNullOrWhiteSpace($Secret)) {
    throw "Missing camera secret. Pass -Secret '<secret>' or set SMART_HOME_CAMERA_SECRET."
}

function Get-Md5Hex {
    param([string]$Text)

    $md5 = [System.Security.Cryptography.MD5]::Create()
    try {
        $bytes = [System.Text.Encoding]::UTF8.GetBytes($Text)
        $hash = $md5.ComputeHash($bytes)
        return -join ($hash | ForEach-Object { $_.ToString("x2") })
    }
    finally {
        $md5.Dispose()
    }
}

function New-PtzUrl {
    $base = $CameraBaseUrl.TrimEnd("/")
    $t = [DateTimeOffset]::Now.ToUnixTimeSeconds()

    $signParams = [ordered]@{
        channelId = "$ChannelId"
        secret = $Secret
        speed = "$Speed"
        t = "$t"
        value = $Direction
    }

    $raw = ($signParams.GetEnumerator() | ForEach-Object { "$($_.Key)=$($_.Value)" }) -join "&"
    $token = Get-Md5Hex $raw

    return "$base/xsw/api/ptz/control?channelId=$ChannelId&speed=$Speed&t=$t&token=$token&value=$Direction"
}

Write-Host "PTZ loop started: $CameraBaseUrl direction=$Direction interval=${IntervalSeconds}s speed=$Speed channelId=$ChannelId"
Write-Host "Press Ctrl+C to stop."

while ($true) {
    $url = New-PtzUrl
    $time = Get-Date -Format "HH:mm:ss"
    try {
        $response = Invoke-WebRequest -UseBasicParsing -Uri $url -Method Get -TimeoutSec 3
        $body = $response.Content
        if ($body.Length -gt 160) {
            $body = $body.Substring(0, 160)
        }
        Write-Host "[$time] OK HTTP $($response.StatusCode) $body"
    }
    catch {
        Write-Host "[$time] ERROR $($_.Exception.Message)"
    }

    Start-Sleep -Seconds $IntervalSeconds
}
