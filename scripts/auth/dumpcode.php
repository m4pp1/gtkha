<?php

// setup a webserver, per https://ubuntu.com/server/docs/how-to-install-and-configure-php
// - via apt, install: apache2 php libapache2-mod-php
// - check in /etc/apache2-mods-enabled for php8 stuff
// -  sudo systemctl restart apache2.service
// copy this file to /var/www/html (retaining filename, dumpcode.php)
// run the scripts, in order

if ($_GET)
{
	$content = $_GET["code"];
	if ($content)
	{
		echo "Your code is: " . PHP_EOL;
		echo $content . PHP_EOL;
	}
	else
	{
		echo "code not present in url\n";
	}
	//file_put_contents("public/code.txt",$content);
}
else
{
	echo "no params\n";
}

?>
