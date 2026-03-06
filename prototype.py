#!/usr/bin/env python3

import json
import re

with open("config.json") as json_file:
    config = json.load(json_file)['config']
with open("data/networks.json") as json_file:
    networks = json.load(json_file)['networks']
with open("data/subs.json") as json_file:
    subs = json.load(json_file)['subs']
bbsdata = {}

for i in range(0,len(networks)):
    if networks[i]['type']=="wwivnet":
        with open(networks[i]['dir']+"bbslist.net") as bbslist:
            for line in bbslist:
                if line[0]=='@':
                    node=re.search(r'^@(\S+)',line)
                    node_value=node.group(1)
                    bbsname=re.findall(r'"(.*?)"',line)
                    bbsname_value=bbsname[-1]
                    if i not in bbsdata:
                        bbsdata[i] = {}
                    bbsdata[i][node_value]=bbsname_value


print(f"|#9Subs hosted by {config['systemname']}")    
for i in subs:
    if (i['nets'] != []) and (i['nets'][0]['host']==0) :
        print(f"Sub Name: {i['name']}")
        print(f"|#1{'='*73}|#0")
        print(f"|#7Network: {networks[i['nets'][0]['net_num']]['name']}")
        print(f"Sub Type: {i['nets'][0]['stype']} ")
        print(f"Sub Host: {networks[i['nets'][0]['net_num']]['sysnum']}")

        print(f"|#1{'='*73}|#0")        
        print("Subscribers:")
        subscriber_file_name = networks[i['nets'][0]['net_num']]['dir']+"n"+i['nets'][0]['stype']+".net"
        subscount=0
        with open(subscriber_file_name) as subscriber_file:
            for line in subscriber_file:
                    subscount+=1
                    nodenum = line.strip()
                    netnum = i['nets'][0]['net_num']
                    bbsname = bbsdata.get(netnum, {}).get(nodenum, 'Not found')
                    print(f"{nodenum:>4} - {bbsname}")
#                    print (bbsdata.get(i['nets'][0]['net_num'], {}))
                    #print (bbsdata.get(i['nets'][0]['net_num'], {}).get(nodenum, {}))
        print(f"|#1{'-' * 73}|#0\n{networks[i['nets'][0]['net_num']]['name']} Systems: {subscount}\n\f")
