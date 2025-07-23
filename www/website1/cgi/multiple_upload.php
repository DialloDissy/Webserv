<?php
// filepath: /home/sbandaog/42/webserv/www/cgi/multiple_upload.php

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

$uploadedFiles = [];
$failedFiles = [];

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

foreach ($parts as $part) {
    if (empty(trim($part)) || $part === '--') continue;
    
    // Split headers and content
    $sections = explode("\r\n\r\n", $part, 2);
    if (count($sections) < 2) continue;
    
    $headers = $sections[0];
    $content = $sections[1];
    
    // Parse Content-Disposition header for files[]
    if (preg_match('/Content-Disposition: form-data; name="files\[\]"; filename="([^"]+)"/', $headers, $fileMatches)) {
        $filename = $fileMatches[1];
        $fileContent = rtrim($content, "\r\n");
        
        if (empty($filename)) {
            $failedFiles[] = [
                'name' => 'Unknown',
                'error' => 'Invalid filename'
            ];
            continue;
        }
        
        $safeName = basename($filename);
        $savePath = $uploadsDir . '/' . $safeName;
        
        // Check if file already exists
        if (file_exists($savePath)) {
            $failedFiles[] = [
                'name' => $filename,
                'error' => 'File already exists'
            ];
            continue;
        }
        
        // Save the file
        if (file_put_contents($savePath, $fileContent) === false) {
            $failedFiles[] = [
                'name' => $filename,
                'error' => 'Failed to save file'
            ];
            continue;
        }
        
        $uploadedFiles[] = [
            'name' => $filename,
            'size' => strlen($fileContent),
            'path' => '/uploads/' . $safeName
        ];
    }
}

// Check if any files were processed
if (empty($uploadedFiles) && empty($failedFiles)) {
    header('Status: 400 Bad Request');
    header('Content-Type: text/html; charset=utf-8');
    echo "<h1>400 Bad Request</h1><p>No files found in upload.</p>";
    exit;
}

// Generate response
$totalSuccess = count($uploadedFiles);
$totalFailed = count($failedFiles);
$allSuccess = $totalFailed === 0;

if ($totalSuccess === 0) {
    header('Status: 400 Bad Request');
} else if ($totalFailed > 0) {
    header('Status: 207 Multi-Status');
} else {
    header('Status: 200 OK');
}

header('Content-Type: text/html; charset=utf-8');
?>
<!DOCTYPE html>
<html lang='en'>
<head>
    <meta charset='UTF-8'>
    <title><?php echo $allSuccess ? 'Upload Successful' : 'Upload Results'; ?></title>
    <style>
        body { font-family: Arial, sans-serif; margin: 2em; background: #f9f9f9; }
        .container { background: #fff; padding: 2em; border-radius: 8px; box-shadow: 0 2px 8px #ccc; max-width: 600px; margin: auto; }
        .success { color: #5cb85c; }
        .warning { color: #f0ad4e; }
        .error { color: #d9534f; }
        .summary { background: #e7f3ff; border: 1px solid #b8daff; border-radius: 4px; padding: 15px; margin: 20px 0; }
        .file-list { margin: 20px 0; }
        .file-item { 
            background: #f8f9fa; 
            border-left: 4px solid #28a745; 
            padding: 10px 15px; 
            margin-bottom: 8px; 
            border-radius: 0 4px 4px 0;
        }
        .file-item.failed { border-left-color: #dc3545; background: #f8d7da; }
        .file-name { font-weight: bold; margin-bottom: 5px; }
        .file-meta { font-size: 12px; color: #666; }
        .error-msg { font-size: 12px; color: #721c24; }
        a { color: #007bff; text-decoration: none; margin: 0 10px; }
        a:hover { text-decoration: underline; }
        .actions { text-align: center; margin-top: 30px; }
    </style>
</head>
<body>
    <div class='container'>
        <?php if ($allSuccess): ?>
            <h2 class='success'>✓ All Files Uploaded Successfully!</h2>
        <?php else: ?>
            <h2 class='warning'>⚠ Upload Results</h2>
        <?php endif; ?>
        
        <div class='summary'>
            <strong>Summary:</strong><br>
            ✓ Successfully uploaded: <?php echo $totalSuccess; ?> file(s)<br>
            <?php if ($totalFailed > 0): ?>
            ✗ Failed uploads: <?php echo $totalFailed; ?> file(s)
            <?php endif; ?>
        </div>

        <?php if (!empty($uploadedFiles)): ?>
        <h3 class='success'>Successfully Uploaded Files:</h3>
        <div class='file-list'>
            <?php foreach ($uploadedFiles as $file): ?>
            <div class='file-item'>
                <div class='file-name'><?php echo htmlspecialchars($file['name']); ?></div>
                <div class='file-meta'>
                    Size: <?php echo number_format($file['size'] / 1024, 2); ?> KB •
                    <a href='<?php echo htmlspecialchars($file['path']); ?>' target='_blank'>View file</a>
                </div>
            </div>
            <?php endforeach; ?>
        </div>
        <?php endif; ?>

        <?php if (!empty($failedFiles)): ?>
        <h3 class='error'>Failed Uploads:</h3>
        <div class='file-list'>
            <?php foreach ($failedFiles as $file): ?>
            <div class='file-item failed'>
                <div class='file-name'><?php echo htmlspecialchars($file['name']); ?></div>
                <div class='error-msg'>Error: <?php echo htmlspecialchars($file['error']); ?></div>
            </div>
            <?php endforeach; ?>
        </div>
        <?php endif; ?>
        
        <div class='actions'>
            <a href='/form/multiple_file_upload.html'>Upload More Files</a>
            <a href='/uploads/'>Browse Uploads</a>
        </div>
    </div>
</body>
</html>