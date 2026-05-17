#!/usr/bin/env php-cgi
<?php
// time out test

// 1. Send the headers immediately
header("Content-Type: text/plain");

// Force headers to be sent to the pipe right now
@ob_flush();
flush();

echo "Starting 30-second PHP simulation...\n";
@ob_flush();
flush();

// 2. Simulate a long-running process (e.g., massive database query)
for ($i = 1; $i <= 6; $i++) {
  sleep(5);
  echo "[" . ($i * 5) . "s] Still working...\n";
  @ob_flush();
  flush();
}

// 3. The final message
echo "CGI finished successfully! (🚨 IF YOU SEE THIS IN YOUR BROWSER, YOUR TIMEOUT FAILED! 🚨)\n";
?>
