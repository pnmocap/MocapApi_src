import datetime

ts = []

for l in open('C:\\work\\mocapapi\\master\\v141\\samples\\jianping\\out.txt', 'rt').readlines():
    if l.startswith('[Device Timestamp]'):
        ts.append(int(l[len('[Device Timestamp]'):]))

print(f'Total Seconds : {(ts[-1]-ts[0])/1000.0}')
for index in range(0, len(ts)-1):
    dt0 = datetime.datetime.fromtimestamp(ts[index]/1000.0)
    dt1 = datetime.datetime.fromtimestamp(ts[index+1]/1000.0)
    if ts[index+1]-ts[index] > 20 :
        print(f'{ts[index]}({dt0}) {ts[index+1]}({dt1}) {ts[index+1]-ts[index]}')