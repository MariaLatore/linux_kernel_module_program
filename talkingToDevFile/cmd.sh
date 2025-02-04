#!/bin/bash
if [ -e char_dev ]; then
	rm char_dev
fi
sudo mknod char_dev c 100 0
sudo chmod 777 char_dev
echo "hello" > char_dev
cat char_dev
