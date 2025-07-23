<?php
// filepath: /home/sbandaog/42/webserv/aaaa/script.php

// Get parameters from the query string
$login = isset($_GET['login']) ? htmlspecialchars($_GET['login']) : '';
$mdp = isset($_GET['mdp']) ? htmlspecialchars($_GET['mdp']) : '';

// Output a simple HTML response
header('Content-Type: text/html; charset=utf-8');

?>
<!DOCTYPE html>
<html>
<head>
    <title>Login Info</title>
</head>
<body>
    <h1>Login Information</h1>
    <p><strong>Login:</strong> <?php echo $login; ?></p>
    <p><strong>Password:</strong> <?php echo $mdp; ?></p>
</body>