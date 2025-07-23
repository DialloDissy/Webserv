<?php

if ($_SERVER["REQUEST_METHOD"] == "POST") {
    // Read raw POST body
    $rawBody = file_get_contents("php://input");
    // Parse the body (assuming application/x-www-form-urlencoded)

    parse_str($rawBody, $postData);

    $name = htmlspecialchars($postData["name"] ?? "");
    $email = htmlspecialchars($postData["email"] ?? "");
    $message = htmlspecialchars($postData["message"] ?? "");

    header('Content-Type: text/html; charset=utf-8');
    // Output a simple HTML page showing the user's entry
    echo "<!DOCTYPE html>";
    echo "<html lang='en'>";
    echo "<head>";
    echo "<meta charset='UTF-8'>";
    echo "<title>Form Submission Received</title>";
    echo "<style>
            body { font-family: Arial, sans-serif; margin: 2em; background: #f9f9f9; }
            .container { background: #fff; padding: 2em; border-radius: 8px; box-shadow: 0 2px 8px #ccc; max-width: 500px; margin: auto; }
            h2 { color: #2c3e50; }
            .entry { margin-bottom: 1em; }
            .label { font-weight: bold; color: #34495e; }
          </style>";
    echo "</head>";
    echo "<body>";
    echo "<div class='container'>";
    echo "<h2>Thank you, $name!</h2>";
    echo "<p>Your message has been received. Here is what you submitted:</p>";
    echo "<div class='entry'><span class='label'>Name:</span> $name</div>";
    echo "<div class='entry'><span class='label'>Email:</span> $email</div>";
    echo "<div class='entry'><span class='label'>Message:</span><br><pre style='background:#eef;padding:1em;border-radius:4px;'>$message</pre></div>";
    echo "</div>";
    echo "</body>";
    echo "</html>";
}
?>