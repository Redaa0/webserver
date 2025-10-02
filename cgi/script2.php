<?php
// A CGI script must send a Content-Type header first.
// We use text/plain to prevent the browser from trying to render HTML.
header("Content-type: text/plain");

echo "✅ PHP Test Successful\n";
echo "--------------------------\n\n";

echo "PHP Version: " . phpversion() . "\n";
echo "Server API: " . php_sapi_name() . "\n";
echo "Running as user: " . get_current_user() . "\n";
?>