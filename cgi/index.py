import cgi
import cgitb

#!/usr/bin/env python3


cgitb.enable()  # Enable debugging

print("Content-Type: text/html\n")
print("<html>")
print("<head><title>Python CGI Test</title></head>")
print("<body>")
print("<h1>Python CGI Test Page</h1>")

form = cgi.FieldStorage()

if form:
	print("<h2>Form Data Received:</h2>")
	print("<ul>")
	for key in form.keys():
		print(f"<li>{key}: {form.getvalue(key)}</li>")
	print("</ul>")
else:
	print("<form method='post' action='index.py'>")
	print("Name: <input type='text' name='name'><br>")
	print("Email: <input type='text' name='email'><br>")
	print("<input type='submit' value='Submit'>")
	print("</form>")

print("</body>")
print("</html>")

