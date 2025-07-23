<?php
// filepath: /home/sbandaog/42/webserv/www/cgi/secret.php
session_start();
if (!isset($_SESSION['user'])) {
    header("Location: login.php");
    exit();
}
?>
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Secret Area - Welcome</title>
    <style>
        body { 
            font-family: Arial, sans-serif; 
            background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
            margin: 0;
            padding: 20px;
            min-height: 100vh;
            display: flex;
            justify-content: center;
            align-items: center;
        }
        .welcome-container {
            background: #fff;
            padding: 40px;
            border-radius: 12px;
            box-shadow: 0 8px 32px rgba(0,0,0,0.2);
            text-align: center;
            max-width: 500px;
            width: 100%;
        }
        .welcome-container h1 {
            color: #333;
            margin-bottom: 10px;
            font-size: 2.2em;
        }
        .user-badge {
            display: inline-block;
            background: #28a745;
            color: white;
            padding: 8px 16px;
            border-radius: 20px;
            font-weight: bold;
            margin: 20px 0;
            font-size: 1.1em;
        }
        .welcome-message {
            color: #666;
            font-size: 1.1em;
            margin: 20px 0;
            line-height: 1.6;
        }
        .secret-content {
            background: #f8f9fa;
            border-left: 4px solid #007bff;
            padding: 20px;
            margin: 30px 0;
            border-radius: 0 8px 8px 0;
            text-align: left;
        }
        .secret-content h3 {
            margin-top: 0;
            color: #333;
        }
        .secret-content ul {
            margin: 0;
            padding-left: 20px;
        }
        .secret-content li {
            margin-bottom: 8px;
            color: #666;
        }
        .actions {
            margin-top: 30px;
        }
        .btn {
            display: inline-block;
            padding: 12px 24px;
            margin: 0 10px;
            text-decoration: none;
            border-radius: 6px;
            font-weight: bold;
            transition: all 0.3s ease;
        }
        .btn-primary {
            background: #007bff;
            color: white;
        }
        .btn-primary:hover {
            background: #0056b3;
            color: white;
        }
        .btn-secondary {
            background: #6c757d;
            color: white;
        }
        .btn-secondary:hover {
            background: #5a6268;
            color: white;
        }
        .btn-danger {
            background: #dc3545;
            color: white;
        }
        .btn-danger:hover {
            background: #c82333;
            color: white;
        }
        .status-indicator {
            position: absolute;
            top: 20px;
            right: 20px;
            background: #28a745;
            color: white;
            padding: 6px 12px;
            border-radius: 12px;
            font-size: 0.8em;
            font-weight: bold;
        }
        .session-info {
            background: #e7f3ff;
            border: 1px solid #b8daff;
            border-radius: 6px;
            padding: 15px;
            margin: 20px 0;
            font-size: 0.9em;
            color: #004085;
        }
    </style>
</head>
<body>
    <div class="welcome-container">
        <div class="status-indicator">🔒 Authenticated</div>
        
        <h1>🎉 Welcome to the Secret Area!</h1>
        
        <div class="user-badge">
            👤 <?php echo htmlspecialchars($_SESSION['user']); ?>
        </div>
        
        <p class="welcome-message">
            Congratulations! You have successfully logged in and gained access to this protected area. 
            This demonstrates session management and authentication in our web server.
        </p>
        
        <div class="secret-content">
            <h3>🔐 Secret Information</h3>
            <p>You now have access to:</p>
            <ul>
                <li>Protected resources and content</li>
                <li>Session-based authentication system</li>
                <li>Secure user area navigation</li>
                <li>PHP session management via CGI</li>
            </ul>
        </div>
        
        <div class="session-info">
            <strong>Session Status:</strong> Active<br>
            <strong>User:</strong> <?php echo htmlspecialchars($_SESSION['user']); ?><br>
            <strong>Access Level:</strong> Authenticated User
        </div>
        
        <div class="actions">
            <a href="/form/" class="btn btn-primary">📝 Go to Forms</a>
            <a href="/uploads/" class="btn btn-secondary">📁 View Uploads</a>
            <a href="logout.php" class="btn btn-danger">🚪 Logout</a>
        </div>
    </div>
</body>
</html>