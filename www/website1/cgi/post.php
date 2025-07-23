<?php
// filepath: /uploads/post.php

// Get the filename from the query string
$filename = isset($_GET['filename']) ? basename($_GET['filename']) : null;

// Only allow .html files for safety
if (!$filename || !preg_match('/\.html$/', $filename)) {
    header('Status: 400 Bad Request');
    echo "Invalid filename.\n";
    exit;
}

// Read the raw POST data
$data = file_get_contents('php://input');

// Prevent file replacement: do not overwrite if file exists
$save_path = __DIR__ . '/../uploads/' . $filename;
if (file_exists($save_path)) {
    header('Content-type: text/plain; charset=utf-8');
    header('Status: 409 Conflict');
    echo "File already exists. Replacement not allowed.\n";
    exit;
}
if (file_put_contents($save_path, $data) === false) {
    header('Content-type: text/plain; charset=utf-8');
    header('Status: 500 Internal Server Error');
    echo "Failed to save file.\n";
    exit;
}

// Respond with success message 
header('Content-type: text/plain; charset=utf-8');
echo "File saved as $filename\n";
?>
