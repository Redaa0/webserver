#!/usr/bin/env python3
import cgi
import cgitb
import datetime
import html

cgitb.enable()  # For debugging

print("Content-Type: text/html")
print()

form = cgi.FieldStorage()
name = form.getfirst("name", "")

print("<html>")
print("<head><title>Welcome!</title></head>")
print("<body>")
print("<h1>Welcome to the Python CGI Demo</h1>")
print(f"<p>Current date and time: {datetime.datetime.now().strftime('%Y-%m-%d %H:%M:%S')}</p>")

if name:
	print(f"<h2>Hello, {html.escape(name)}!</h2>")
else:
	print("<h2>Please enter your name:</h2>")
	print("""
		<form method="post">
			<input type="text" name="name" placeholder="Your name">
			<input type="submit" value="Greet me">
		</form>
	""")

print("</body>")
print("</html>")