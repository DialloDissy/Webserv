#!/usr/bin/php-cgi
<?php
header('Content-Type: text/html; charset=UTF-8');
?>
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Redirection Notice</title>
</head>
<body>
    <h1>Redirection Notice</h1>
    <p>You were most probably redirected by a CGI local redir.</p>
    <h2>Query Parameters</h2>
    <ul>
    <?php
    foreach ($_GET as $key => $value) {
        echo '<li>' . htmlspecialchars($key) . ': ' . htmlspecialchars($value) . '</li>';
    }
    if (empty($_GET)) {
        echo '<li>No query parameters found.</li>';
    }
    ?>
    </ul>
</body>
</html>