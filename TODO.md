# TODO: For ESP32 board

- make esp32 as master
- use seperate files for esp32 like wifi_config32, web_interface32 
- use wifi config for standart configuration wifi for esp32 
- use web_ interface for all configuration of webserver on esp32. 
- use modern ui for interface
- use littlefs for save portability update configuration

Add thia logic for webserver
- on homepage or main index of webserver is will be show tabs. Device, billing, setup, update

This is for device tab

- devices tab is for homepage. On this tab will be show the list of registered device with horizontally format from. Device name, status, timer input,  start and pause button, stop button, countdown time, and bill button
- device name : name of device
- status : for information of device with dot color, red is disconnect or error, yellow is standby,  green is running, blue ready for billed
- timer input : dropdown option from 1 hour until 5 hour
- start and pause button : button for start and pause
- stop button : button for stop running timer then make bill button enable
- countdown time : if dropdown timer setted the time will be show in here then if start button pressed, time coundown will start and pause if stop timer is reset
- bill button : if status ready for bill. Bill button will active and when it pressed will have pop up and count the timer and cost of payment and additional cost then hit save to save log to billing tab

This is for billing tab
- on billing tab that will be as history bill log what already saved from device before in 2 days maksimum. 
- list of bill history is date/time, device name, duration, additional cost, and total payment
- in above of history list add total income sum from all total payment in 24hours

Setup tab
- add button of  wifi setup, device setup, billing setup

Wifi setup
- checkbox for option and switch conetivity using router or hotspot
- if hotspot ssid box need to input and pasword then hit save button, but if not have any change the hotspot ssid and pasword will use default
- if router checkbox choosed the ssid will transform to dropdown as wifi available nearby. Then input passwords and save button to make switch connections

Device setup
- on this tab add (+) button for adding device. 
- when (+) button pressed popup form. Like devices name, ip address, mac address then save button to save the device as registered device. 
- show list info of the device after saved on this tabs. 

Billing setup
- for setup billing per hour cost. Not countin minute. All is fix per hours as timer setted in device tab

Update tab
- for upload update firmware by ota


