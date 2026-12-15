#!/bin/bash

declare -a platforms=("kirigami" "uuitk" "silica" "qtcontrols")

export LC_ALL=C
IFS=$'\n'

for platform in ${platforms[@]}; do

    (
        echo "<RCC>"
        echo "    <qresource prefix=\"/\">"
        for i in $(find ./qml/components/app.$platform ./qml/components/platform.$platform -name '*.qml' -o -name '*.svg' 2>/dev/null|sort); do
            x=${i/.$platform/}
            echo "        <file alias=\"$x\">$i</file>";
        done

        for i in $(find ./qml/components/ -maxdepth 1 -type f|sort); do
            echo "        <file>$i</file>";
        done
        echo "    </qresource>"
        echo "</RCC>"
    ) > platform-${platform}.qrc

done
