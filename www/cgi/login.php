<?php
// filepath: /home/sbandaog/42/webserv/www/cgi/login.php

session_start();

if ($_SERVER['REQUEST_METHOD'] === 'POST') {
    // Read raw POST data
    $rawData = file_get_contents('php://input');
    
    // Parse form data manually
    $postData = array();
    if (!empty($rawData)) {
        parse_str($rawData, $postData);
    }
    
    // Debug: log what we received
    error_log("Raw data: " . $rawData);
    error_log("Parsed data: " . print_r($postData, true));
    
    if (isset($postData['username']) && !empty($postData['username'])) {
        $_SESSION['user'] = $postData['username'];
        header("Location: secret.php");
        exit();
    }
}
?>
<!DOCTYPE html>
<html>
<head>
    <title>Login</title>
    <style>
        body { font-family: Arial, sans-serif; max-width: 400px; margin: 50px auto; }
        form { background: #f5f5f5; padding: 20px; border-radius: 8px; }
        input[type="text"] { width: 100%; padding: 8px; margin: 8px 0; }
        input[type="submit"] { background: #007bff; color: white; padding: 10px 20px; border: none; border-radius: 4px; }
    </style>
</head>
<body>
    <h2>Login</h2>
    <form method="POST">
        <label>Username:</label>
        <input type="text" name="username" required />
        <input type="submit" value="Login" />
    </form>
</body>
</html>