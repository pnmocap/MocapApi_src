# 关于通信底层
&emsp;&emsp;继续基于UDP/TCP直接进行通信不封装。这里有两个方案：

## 直接复用现有通道

## 另开命令通道

# 关于双向通信消息编码

&emsp;&emsp;

##### 数据标记
###### 姿态数据标记
```
const uint16_t kBeginTag = 0xDDFF;
const uint16_t kEndTag = 0xEEFF;
```
###### 中间数据标记
```
const uint16_t kBeginTag = 0xDCCF;
const uint16_t kEndTag = 0xECCF;
```

###### 双向通信消息标记
```
const uint16_t kBeginTag = 0XD4DF;
const uint16_t kEndTag = 0xE4DF;
```
##### 消息结构体
```
struct MESSAGE
{
    uint16_t beginTag;
    uint16_t subTag;
    uint32_t bytesLength;
    uint8_t bytes[0];   // 不定长
    uint16_t endTag;
};
```

以json为消息基础协议的subTag消息标记
```
const uint32_t kTag = 0X004A;
```
如需压缩则以json为消息基础协议的subTag消息标记是

```
const uint32_t kTag = 0X434A;
```