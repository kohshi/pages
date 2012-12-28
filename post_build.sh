#!/bin/bash

if [ ! -e ePages.app/Contents/Frameworks ];then
    mkdir ePages.app/Contents/Frameworks
fi

cp -R external/qwt/release/MacOS/qwt.framework ePages.app/Contents/Frameworks/

cp -R external/quazip/release/MacOS/quazip.framework ePages.app/Contents/Frameworks/




