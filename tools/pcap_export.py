#!/usr/bin/env python3
"""
pcap_export.py — 从 pcapng 文件中提取指定协议/端口的数据，导出为二进制或文本格式，
供 C++ 程序后续分析使用。

用法示例:
    python pcap_export.py -f capture.pcapng -p 9000 --proto udp -o output.bin
    python pcap_export.py -f capture.pcapng -p 9000 --proto tcp -o output.bin --text
    python pcap_export.py -f capture.pcapng -p 9000 --proto udp --both-ports
"""

import argparse
import struct
import sys
import os

try:
    from scapy.all import rdpcap, TCP, UDP, IP
except ImportError:
    print("错误: 未找到 scapy，请先安装: pip install scapy", file=sys.stderr)
    sys.exit(1)


def parse_args():
    parser = argparse.ArgumentParser(
        description="从 pcapng 提取 TCP/UDP 数据包，导出含时间戳的数据供 C++ 分析"
    )
    parser.add_argument("file", help="输入 pcapng 文件路径")
    parser.add_argument("-p", "--port", required=True, type=int, help="目标端口号")
    parser.add_argument(
        "--proto",
        choices=["tcp", "udp"],
        default="udp",
        help="协议类型: tcp 或 udp（默认: udp）",
    )
    parser.add_argument(
        "-o", "--output", default=None,
        help="输出文件路径（默认: <输入文件名>_<proto>_<port>.bin/.txt）"
    )
    parser.add_argument(
        "--text", action="store_true",
        help="输出文本格式（默认: 二进制格式）"
    )
    parser.add_argument(
        "--both-ports", action="store_true",
        help="匹配源端口或目的端口（默认: 仅目的端口）"
    )
    parser.add_argument(
        "--src-ip", default=None,
        help="只导出来自指定源 IP 的包（可选过滤）"
    )
    parser.add_argument(
        "--dst-ip", default=None,
        help="只导出目的 IP 为指定地址的包（可选过滤）"
    )
    return parser.parse_args()


def match_packet(pkt, proto, port, both_ports, src_ip, dst_ip):
    """判断数据包是否符合过滤条件"""
    if proto == "udp":
        if not pkt.haslayer(UDP):
            return False
        layer = pkt[UDP]
    else:
        if not pkt.haslayer(TCP):
            return False
        layer = pkt[TCP]

    if both_ports:
        if layer.dport != port and layer.sport != port:
            return False
    else:
        if layer.dport != port:
            return False

    if pkt.haslayer(IP):
        if src_ip and pkt[IP].src != src_ip:
            return False
        if dst_ip and pkt[IP].dst != dst_ip:
            return False

    return True


def export_binary(packets_data, output_path):
    """
    二进制格式（供 C++ 直接 fread）:
    每条记录:
        [uint64_t  timestamp_us]   — Unix 时间戳，微秒
        [uint32_t  payload_len]    — 载荷字节数
        [uint8_t   payload[N]]     — 载荷数据
    """
    with open(output_path, "wb") as f:
        for ts_us, payload in packets_data:
            f.write(struct.pack("<QI", ts_us, len(payload)))
            f.write(payload)
    print(f"[二进制] 已写入 {len(packets_data)} 条记录 -> {output_path}")


def export_text(packets_data, output_path):
    """
    文本格式:
    每行: <timestamp_us> <hex_payload>
    首行为列头注释，方便 C++ sscanf 跳过。
    """
    with open(output_path, "w", encoding="utf-8") as f:
        f.write("# timestamp_us hex_payload\n")
        for ts_us, payload in packets_data:
            f.write(f"{ts_us} {payload.hex()}\n")
    print(f"[文本]   已写入 {len(packets_data)} 条记录 -> {output_path}")


def default_output_path(input_path, proto, port, text):
    base = os.path.splitext(input_path)[0]
    ext = ".txt" if text else ".bin"
    return f"{base}_{proto}_{port}{ext}"


def main():
    args = parse_args()

    if not os.path.isfile(args.file):
        print(f"错误: 文件不存在: {args.file}", file=sys.stderr)
        sys.exit(1)

    print(f"读取: {args.file}")
    try:
        pkts = rdpcap(args.file)
    except Exception as e:
        print(f"错误: 无法读取 pcapng 文件: {e}", file=sys.stderr)
        sys.exit(1)

    print(f"共 {len(pkts)} 个数据包，过滤 {args.proto.upper()} 端口 {args.port} ...")

    packets_data = []
    for pkt in pkts:
        if not match_packet(pkt, args.proto, args.port,
                            args.both_ports, args.src_ip, args.dst_ip):
            continue

        # 时间戳：scapy 的 time 字段是浮点秒，转换为微秒整数
        ts_us = int(float(pkt.time) * 1_000_000)

        # 载荷：UDP/TCP payload（Raw 层）
        if args.proto == "udp":
            payload = bytes(pkt[UDP].payload)
        else:
            payload = bytes(pkt[TCP].payload)

        if len(payload) == 0:
            continue  # 跳过无载荷的包（如纯 ACK）

        packets_data.append((ts_us, payload))

    print(f"匹配到 {len(packets_data)} 个有效数据包")

    if len(packets_data) == 0:
        print("没有匹配数据，未生成输出文件。")
        return

    output_path = args.output or default_output_path(args.file, args.proto, args.port, args.text)

    if args.text:
        export_text(packets_data, output_path)
    else:
        export_binary(packets_data, output_path)

    # 打印统计信息
    ts_list = [ts for ts, _ in packets_data]
    duration_s = (ts_list[-1] - ts_list[0]) / 1_000_000.0
    total_bytes = sum(len(p) for _, p in packets_data)
    print(f"时间范围: {ts_list[0]} ~ {ts_list[-1]} us  ({duration_s:.3f} 秒)")
    print(f"总载荷:   {total_bytes} 字节")


if __name__ == "__main__":
    main()
