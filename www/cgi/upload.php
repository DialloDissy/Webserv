<?php
// filepath: /home/sbandaog/42/webserv/www/cgi/upload.php

// Check if it's a POST request
if ($_SERVER['REQUEST_METHOD'] !== 'POST') {
    header('Status: 405 Method Not Allowed');
    header('Content-Type: text/html; charset=utf-8');
    echo "<h1>405 Method Not Allowed</h1><p>Only POST requests are allowed.</p>";
    exit;
}

// Read raw POST data
$rawData = file_get_contents('php://input');
if (empty($rawData)) {
    header('Status: 400 Bad Request');
    header('Content-Type: text/html; charset=utf-8');
    echo "<h1>400 Bad Request</h1><p>No data received.</p>";
    exit;
}

// Parse multipart data manually
$contentType = $_SERVER['CONTENT_TYPE'] ?? '';
if (!preg_match('/boundary=(.+)/', $contentType, $matches)) {
    header('Status: 400 Bad Request');
    header('Content-Type: text/html; charset=utf-8');
    echo "<h1>400 Bad Request</h1><p>Invalid content type.</p>";
    exit;
}

$boundary = '--' . $matches[1];
$parts = explode($boundary, $rawData);

$filename = '';
$fileContent = '';

foreach ($parts as $part) {
    if (empty(trim($part)) || $part === '--') continue;
    
    // Split headers and content
    $sections = explode("\r\n\r\n", $part, 2);
    if (count($sections) < 2) continue;
    
    $headers = $sections[0];
    $content = $sections[1];
    
    // Parse Content-Disposition header
    if (preg_match('/Content-Disposition: form-data; name="file"; filename="([^"]+)"/', $headers, $fileMatches)) {
        $filename = $fileMatches[1];
        $fileContent = rtrim($content, "\r\n");
        break;
    }
}

if (empty($filename) || empty($fileContent)) {
    header('Status: 400 Bad Request');
    header('Content-Type: text/html; charset=utf-8');
    echo "<h1>400 Bad Request</h1><p>No file found in upload.</p>";
    exit;
}

// Create uploads directory if it doesn't exist
$uploadsDir = __DIR__ . '/../uploads';
if (!is_dir($uploadsDir)) {
    if (!mkdir($uploadsDir, 0755, true)) {
        header('Status: 500 Internal Server Error');
        header('Content-Type: text/html; charset=utf-8');
        echo "<h1>500 Internal Server Error</h1><p>Failed to create uploads directory.</p>";
        exit;
    }
}

$savePath = $uploadsDir . '/' . basename($filename);

// Check if file already exists
if (file_exists($savePath)) {
    header('Status: 409 Conflict');
    header('Content-Type: text/html; charset=utf-8');
    echo "<!DOCTYPE html>
    <html lang='en'>
    <head>
        <meta charset='UTF-8'>
        <title>Upload Failed</title>
        <style>
            body { font-family: Arial, sans-serif; margin: 2em; background: #f9f9f9; }
            .container { background: #fff; padding: 2em; border-radius: 8px; box-shadow: 0 2px 8px #ccc; max-width: 500px; margin: auto; text-align: center; }
            .error { color: #d9534f; }
            a { color: #007bff; text-decoration: none; }
            a:hover { text-decoration: underline; }
        </style>
    </head>
    <body>
        <div class='container'>
            <h2 class='error'>Upload Failed</h2>
            <p>File <strong>$filename</strong> already exists.</p>
            <p><a href='/form/file_upload.html'>Try again with a different file</a></p>
        </div>
    </body>
    </html>";
    exit;
}

// Save the file
if (file_put_contents($savePath, $fileContent) === false) {
    header('Status: 500 Internal Server Error');
    header('Content-Type: text/html; charset=utf-8');
    echo "<h1>500 Internal Server Error</h1><p>Failed to save uploaded file.</p>";
    exit;
}

// Success response
$fileSize = strlen($fileContent);
header('Content-Type: text/html; charset=utf-8');
echo "<!DOCTYPE html>
<html lang='en'>
<head>
    <meta charset='UTF-8'>
    <title>Upload Successful</title>
    <style>
        body { font-family: Arial, sans-serif; margin: 2em; background: #f9f9f9; }
        .container { background: #fff; padding: 2em; border-radius: 8px; box-shadow: 0 2px 8px #ccc; max-width: 500px; margin: auto; text-align: center; }
        .success { color: #5cb85c; }
        .file-info { background: #f8f9fa; padding: 1em; border-radius: 4px; margin: 1em 0; text-align: left; }
        .label { font-weight: bold; color: #495057; }
        a { color: #007bff; text-decoration: none; margin: 0 10px; }
        a:hover { text-decoration: underline; }
    </style>
</head>
<body>
    <div class='container'>
        <h2 class='success'>✓ Upload Successful!</h2>
        <p>Your file has been uploaded successfully.</p>
        
        <div class='file-info'>
            <div><span class='label'>Filename:</span> $filename</div>
            <div><span class='label'>Size:</span> " . number_format($fileSize / 1024, 2) . " KB</div>
            <div><span class='label'>Saved to:</span> /uploads/$filename</div>
        </div>
        
        <p>
            <a href='/form/file_upload.html'>Upload another file</a>
            <a href='/uploads/$filename'>View uploaded file</a>
        </p>
    </div>
</body>
</html>";
?>