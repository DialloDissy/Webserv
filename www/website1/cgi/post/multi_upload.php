<?php
// filepath: /home/sbandaog/42/webserv/www/website1/cgi/post/multi_upload.php

header('Content-Type: text/html; charset=utf-8');

// Custom multipart parser function
function parseMultipartFormData($rawBody, $boundary) {
    $files = [];
    $parts = explode('--' . $boundary, $rawBody);
    
    foreach ($parts as $part) {
        if (empty(trim($part)) || $part == '--') continue;
        
        // Split headers and content
        $headerEnd = strpos($part, "\r\n\r\n");
        if ($headerEnd === false) continue;
        
        $headers = substr($part, 0, $headerEnd);
        $content = substr($part, $headerEnd + 4);
        
        // Remove trailing CRLF
        $content = rtrim($content, "\r\n");
        
        // Parse Content-Disposition header
        if (preg_match('/Content-Disposition:\s*form-data;\s*name="([^"]+)"(?:;\s*filename="([^"]*)")?/i', $headers, $matches)) {
            $fieldName = $matches[1];
            $fileName = isset($matches[2]) ? $matches[2] : null;
            
            if ($fileName !== null && $fileName !== '') {
                // This is a file upload
                $contentType = 'application/octet-stream';
                if (preg_match('/Content-Type:\s*([^\r\n]+)/i', $headers, $typeMatch)) {
                    $contentType = trim($typeMatch[1]);
                }
                
                $files[] = [
                    'name' => $fileName,
                    'content' => $content,
                    'size' => strlen($content),
                    'type' => $contentType,
                    'field' => $fieldName
                ];
            }
        }
    }
    
    return $files;
}

// Check if this is a POST request
$isPost = $_SERVER["REQUEST_METHOD"] == "POST";
$uploadResults = [];
$totalFiles = 0;
$successCount = 0;
$errorCount = 0;
$currentTime = date('Y-m-d H:i:s');
$uploadDir = "../../uploads/";

if ($isPost) {
    // Get raw POST data
    $rawBody = file_get_contents("php://input");
    $contentType = $_SERVER["CONTENT_TYPE"] ?? '';
    
    // Extract boundary from Content-Type
    if (preg_match('/boundary=([^;]+)/', $contentType, $matches)) {
        $boundary = trim($matches[1], '"');
        
        // Ensure upload directory exists
        if (!is_dir($uploadDir)) {
            mkdir($uploadDir, 0755, true);
        }
        
        // Parse multipart data
        $files = parseMultipartFormData($rawBody, $boundary);
        $totalFiles = count($files);
        
        // Process each uploaded file
        foreach ($files as $file) {
            $fileName = $file['name'];
            $fileContent = $file['content'];
            $fileSize = $file['size'];
            $fileType = $file['type'];
            
            $result = [
                'name' => htmlspecialchars($fileName),
                'size' => $fileSize,
                'type' => $fileType,
                'status' => 'error',
                'message' => 'Unknown error'
            ];
            
            if ($fileSize > 0 && !empty($fileName)) {
                $targetPath = $uploadDir . basename($fileName);
                
                if (file_put_contents($targetPath, $fileContent) !== false) {
                    $result['status'] = 'success';
                    $result['message'] = 'Upload successful';
                    $result['path'] = $targetPath;
                    $successCount++;
                } else {
                    $result['message'] = 'Failed to write file';
                    $errorCount++;
                }
            } else {
                $result['message'] = 'Empty file or invalid filename';
                $errorCount++;
            }
            
            $uploadResults[] = $result;
        }
    } else {
        $errorCount = 1;
        $uploadResults[] = [
            'name' => 'Unknown',
            'size' => 0,
            'type' => 'Unknown',
            'status' => 'error',
            'message' => 'Invalid multipart boundary'
        ];
    }
}
?>
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title><?php echo $isPost ? 'Files Uploaded Successfully' : 'Multi-File Upload Demo'; ?> - Webserv</title>
    <link rel="stylesheet" href="../../css/style.css">
    <link href="https://fonts.googleapis.com/css2?family=Inter:wght@300;400;500;600;700&display=swap" rel="stylesheet">
    <style>
        .upload-theme {
            background: linear-gradient(135deg, <?php echo $isPost ? '#8e44ad 0%, #9b59b6 100%' : '#e74c3c 0%, #f39c12 100%'; ?>);
        }
        .upload-card {
            background: white;
            border-left: 6px solid <?php echo $isPost ? '#8e44ad' : '#e74c3c'; ?>;
            border-radius: 12px;
            padding: 30px;
            margin: 20px 0;
            box-shadow: 0 8px 25px rgba(<?php echo $isPost ? '142, 68, 173' : '231, 76, 60'; ?>, 0.15);
        }
        .upload-zone {
            border: 3px dashed #ddd;
            border-radius: 12px;
            padding: 60px 20px;
            text-align: center;
            background: #fafafa;
            transition: all 0.3s ease;
            cursor: pointer;
            position: relative;
            overflow: hidden;
        }
        .upload-zone:hover, .upload-zone.dragover {
            border-color: #e74c3c;
            background: #fff5f5;
        }
        .upload-zone input[type="file"] {
            position: absolute;
            left: 0;
            top: 0;
            width: 100%;
            height: 100%;
            opacity: 0;
            cursor: pointer;
        }
        .upload-btn {
            width: 100%;
            padding: 15px;
            background: linear-gradient(135deg, <?php echo $isPost ? '#8e44ad, #9b59b6' : '#e74c3c, #f39c12'; ?>);
            color: white;
            border: none;
            border-radius: 8px;
            font-size: 16px;
            font-weight: 600;
            cursor: pointer;
            transition: all 0.3s ease;
            margin-top: 20px;
        }
        .upload-btn:hover:not(:disabled) {
            transform: translateY(-2px);
            box-shadow: 0 8px 25px rgba(<?php echo $isPost ? '142, 68, 173' : '231, 76, 60'; ?>, 0.3);
        }
        .upload-btn:disabled {
            background: #ccc;
            cursor: not-allowed;
            transform: none;
        }
        .upload-badge {
            background: linear-gradient(45deg, <?php echo $isPost ? '#8e44ad, #9b59b6' : '#e74c3c, #f39c12'; ?>);
            color: white;
            padding: 8px 16px;
            border-radius: 20px;
            font-weight: bold;
            display: inline-block;
            margin: 10px 0;
        }
        .highlight {
            color: <?php echo $isPost ? '#8e44ad' : '#e74c3c'; ?>;
            font-weight: bold;
        }
        .file-list {
            margin: 20px 0;
        }
        .file-item {
            display: flex;
            align-items: center;
            gap: 15px;
            padding: 15px;
            background: #f8f9fa;
            border: 1px solid #e9ecef;
            border-radius: 8px;
            margin-bottom: 10px;
        }
        .file-item.success {
            background: #d4edda;
            border-color: #c3e6cb;
        }
        .file-item.error {
            background: #f8d7da;
            border-color: #f5c6cb;
        }
        .file-icon {
            font-size: 1.5rem;
            min-width: 30px;
        }
        .file-details {
            flex: 1;
        }
        .file-details h4 {
            margin: 0 0 5px 0;
            font-size: 14px;
            color: #333;
        }
        .file-meta {
            color: #666;
            font-size: 12px;
        }
        .file-status {
            font-weight: bold;
            padding: 5px 10px;
            border-radius: 4px;
            font-size: 12px;
        }
        .status-success {
            background: #28a745;
            color: white;
        }
        .status-error {
            background: #dc3545;
            color: white;
        }
        .files-preview {
            margin-top: 20px;
            display: none;
        }
        .summary-card {
            background: <?php echo $isPost ? ($errorCount > 0 ? '#fff3cd' : '#d4edda') : '#e7f3ff'; ?>;
            border: 1px solid <?php echo $isPost ? ($errorCount > 0 ? '#ffeaa7' : '#c3e6cb') : '#b8daff'; ?>;
            border-left: 4px solid <?php echo $isPost ? ($errorCount > 0 ? '#f39c12' : '#28a745') : '#007bff'; ?>;
            border-radius: 8px;
            padding: 20px;
            margin: 20px 0;
            text-align: center;
        }
        .data-table {
            width: 100%;
            border-collapse: collapse;
            margin: 20px 0;
        }
        .data-table th, .data-table td {
            text-align: left;
            padding: 15px;
            border-bottom: 1px solid #ddd;
        }
        .data-table th {
            background: #f8f9fa;
            font-weight: 600;
            color: #333;
        }
        .data-table tr:hover {
            background: <?php echo $isPost ? '#f8f5ff' : '#fff5f5'; ?>;
        }
        .code-block {
            background: #2d3748;
            color: #e2e8f0;
            padding: 20px;
            border-radius: 8px;
            font-family: monospace;
            margin: 15px 0;
            border-left: 4px solid <?php echo $isPost ? '#8e44ad' : '#e74c3c'; ?>;
            font-size: 14px;
        }
        .debug {
            background: #f8f9fa;
            border: 1px solid #ddd;
            padding: 10px;
            margin: 10px 0;
            border-radius: 4px;
            font-family: monospace;
            font-size: 12px;
        }
    </style>
</head>
<body class="upload-theme">
    <div class="background-pattern"></div>
    
    <header>
        <div class="header-content">
            <div class="logo">
                <div class="logo-icon"><?php echo $isPost ? '📤' : '📁'; ?></div>
                <h1><?php echo $isPost ? 'Files Uploaded Successfully' : 'Multi-File Upload Demo'; ?></h1>
            </div>
            <p class="subtitle"><?php echo $isPost ? 'Your files have been processed by PHP CGI' : 'Test multiple file upload with multipart/form-data'; ?></p>
        </div>
    </header>

    <main class="container">
        <section class="intro">
            <?php if ($isPost): ?>
                <h2>📤 Upload Results</h2>
                <p>Processing completed for <?php echo $totalFiles; ?> file(s)</p>
                <div class="upload-badge">📝 Processed at <?php echo $currentTime; ?></div>
            <?php else: ?>
                <h2>📁 Multiple File Upload</h2>
                <p>Upload multiple files simultaneously to the server</p>
                <div class="upload-badge">🌐 POST → PHP CGI Processing</div>
            <?php endif; ?>
        </section>

        <?php if ($isPost): ?>
            <!-- UPLOAD RESULTS PAGE -->
            <div class="summary-card">
                <h3 style="margin-bottom: 15px;">📊 Upload Summary</h3>
                <div style="display: flex; justify-content: space-around; flex-wrap: wrap; gap: 20px;">
                    <div>
                        <div style="font-size: 2rem; font-weight: bold; color: #007bff;"><?php echo $totalFiles; ?></div>
                        <div>Total Files</div>
                    </div>
                    <div>
                        <div style="font-size: 2rem; font-weight: bold; color: #28a745;"><?php echo $successCount; ?></div>
                        <div>Successful</div>
                    </div>
                    <div>
                        <div style="font-size: 2rem; font-weight: bold; color: #dc3545;"><?php echo $errorCount; ?></div>
                        <div>Failed</div>
                    </div>
                </div>
            </div>

            <div class="upload-card">
                <h3 style="color: #8e44ad; margin-bottom: 20px;">📋 File Upload Details</h3>
                <div class="file-list">
                    <?php foreach ($uploadResults as $result): ?>
                        <div class="file-item <?php echo $result['status']; ?>">
                            <span class="file-icon"><?php echo $result['status'] === 'success' ? '✅' : '❌'; ?></span>
                            <div class="file-details">
                                <h4><?php echo $result['name']; ?></h4>
                                <div class="file-meta">
                                    <?php echo number_format($result['size'] / 1024, 2); ?> KB • <?php echo $result['type']; ?>
                                </div>
                            </div>
                            <div class="file-status status-<?php echo $result['status']; ?>">
                                <?php echo $result['message']; ?>
                            </div>
                        </div>
                    <?php endforeach; ?>
                </div>
            </div>

            <section class="back-navigation" style="text-align: center;">
                <a href="<?php echo $_SERVER["SCRIPT_NAME"]; ?>" class="back-button" style="background: rgba(255, 255, 255, 0.9);">
                    <span class="back-button-icon">⬅️</span>
                    <span>Upload More Files</span>
                </a>
            </section>

        <?php else: ?>
            <!-- UPLOAD FORM PAGE -->
            <div class="upload-card">
                <h3 style="color: #e74c3c; margin-bottom: 20px;">📤 Select Multiple Files</h3>
                
                <!-- Debug Info -->
                <div class="debug" id="debug">
                    JavaScript Status: Loading...
                </div>
                
                <form id="uploadForm" action="<?php echo $_SERVER["SCRIPT_NAME"]; ?>" method="POST" enctype="multipart/form-data">
                    <div class="upload-zone" id="uploadZone">
                        <div style="pointer-events: none;">
                            <div style="font-size: 4rem; margin-bottom: 20px; color: #ccc;">📁</div>
                            <h3 style="margin: 0 0 10px 0; color: #333;">Choose files or drag them here</h3>
                            <p style="margin: 0; color: #666;">You can select multiple files at once</p>
                        </div>
                        <input type="file" id="fileInput" name="files[]" multiple>
                    </div>

                    <div class="files-preview" id="filesPreview">
                        <h4 style="margin: 0 0 15px 0; color: #333;">Selected Files:</h4>
                        <div id="filesList"></div>
                        <div class="summary-card" id="summary"></div>
                    </div>

                    <button type="submit" id="submitBtn" class="upload-btn">
                        Select files to upload
                    </button>
                </form>
            </div>
        <?php endif; ?>
    </main>

    <footer style="background: rgba(0, 0, 0, 0.2);">
        <div class="footer-content">
            <p>&copy; 2025 Webserv Project. <?php echo $isPost ? 'Files processed by PHP CGI.' : 'Multi-file upload demonstration.'; ?></p>
        </div>
    </footer>

    <?php if (!$isPost): ?>
    <script>
    document.addEventListener('DOMContentLoaded', function() {
        console.log('DOM Content Loaded');
        
        // Get elements
        const fileInput = document.getElementById('fileInput');
        const submitBtn = document.getElementById('submitBtn');
        const filesPreview = document.getElementById('filesPreview');
        const filesList = document.getElementById('filesList');
        const summary = document.getElementById('summary');
        const debug = document.getElementById('debug');
        
        // Check if elements exist
        if (!fileInput || !submitBtn) {
            debug.innerHTML = 'ERROR: Required elements not found!';
            console.error('Required elements not found');
            return;
        }
        
        debug.innerHTML = 'JavaScript loaded successfully. Waiting for file selection...';
        
        // Simple file input change handler
        fileInput.addEventListener('change', function(e) {
            console.log('File input changed');
            const files = Array.from(e.target.files);
            
            debug.innerHTML = `File selection detected: ${files.length} file(s) selected`;
            
            if (files.length === 0) {
                submitBtn.disabled = true;
                submitBtn.textContent = 'Select files to upload';
                filesPreview.style.display = 'none';
                debug.innerHTML += '<br>No files selected - button disabled';
                return;
            }
            
            // Enable button immediately
            submitBtn.disabled = false;
            submitBtn.textContent = `📤 Upload ${files.length} File(s)`;
            
            // Show file preview
            filesPreview.style.display = 'block';
            
            let totalSize = 0;
            let filesHtml = '';
            
            files.forEach((file, index) => {
                totalSize += file.size;
                filesHtml += `
                    <div class="file-item">
                        <span class="file-icon">📄</span>
                        <div class="file-details">
                            <h4>${file.name}</h4>
                            <div class="file-meta">
                                ${(file.size / 1024).toFixed(2)} KB • ${file.type || 'Unknown type'}
                            </div>
                        </div>
                    </div>
                `;
            });
            
            filesList.innerHTML = filesHtml;
            summary.innerHTML = `
                <strong>Total:</strong> ${files.length} file(s) • ${(totalSize / 1024).toFixed(2)} KB
            `;
            
            debug.innerHTML += `<br>Button enabled! Ready to upload ${files.length} files`;
            console.log('Button should now be enabled');
        });
        
        // Form submission
        document.getElementById('uploadForm').addEventListener('submit', function(e) {
            const files = fileInput.files;
            if (files.length === 0) {
                e.preventDefault();
                alert('Please select files first!');
                return;
            }
            
            submitBtn.textContent = '⏳ Uploading...';
            debug.innerHTML = 'Form submitted - uploading files...';
        });
        
        console.log('Event listeners attached');
    });
    </script>
    <?php endif; ?>
</body>
</html>