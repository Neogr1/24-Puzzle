from prep import dev
ids=[20174,40411,10043,20003,20227,20256,351,20134]
if __name__=='__main__':
    d=dev()
    with open('spread.in','w') as f:
        for i in ids:print(i,d[i][1]+2,*d[i][0],file=f)
    with open('span.cfg','w')as f:
        for method,first,period in [(27,0,16),(29,8,0),(27,-8,0),(27,0,32),(27,-12,0),(1,0,24),(1,181,0),(1,0,0),(1,-8,0),(28,0,32),(16,0,24),(30,0,24)]:
            for width in [8192,16384]:
                print(method,first,period,width,0,181,width,file=f)
