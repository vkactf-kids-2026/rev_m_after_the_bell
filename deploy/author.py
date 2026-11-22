#!/usr/bin/env python3
"""Organizer-only deterministic replay generator."""
from pathlib import Path
import random
import struct

ROOT = Path(__file__).resolve().parents[1]
FLAG = 'vka{b3ll_l4t3r}'
ROUTE = ''.join('wasd'[(byte >> shift) & 3]
                for byte in FLAG[4:-1].encode('ascii') for shift in (6,4,2,0))
MASK = 0xffffffff

def xs(x):
    x ^= (x << 13) & MASK
    x ^= x >> 17
    return (x ^ (x << 5)) & MASK

def rol(x,r,bits=32):
    x &= (1<<bits)-1
    r %= bits
    return ((x << r) | (x >> ((bits-r)%bits))) & ((1<<bits)-1)

def tick(state,cmd,t,board):
    x,y,f,e,a = state
    f = (f + (0,3,2,1)[cmd] + (e>>7)) & 3
    x = (x + (0,1,0,-1)[f]) & 7
    y = (y + (-1,0,1,0)[f]) & 7
    bell = rol((board[y*8+x]*13) ^ (x*17+y*29) ^ ((t*7)&255),f+1,8)
    a = (rol(a ^ (((e+0x9d)*0x01010101)&MASK),5) + bell*0x045d9f3b + (cmd+1)*0x9e3779b1) & MASK
    return x,y,f,(bell ^ (e>>1) ^ (cmd*41)) & 255,a

def state_bytes(state):
    return struct.pack('<4BI',*state)

def mask_record(raw,previous,group):
    x,y,f,e,a = previous
    s = a ^ (e<<24) ^ (x<<16) ^ (y<<8) ^ f ^ 0xa53c19e7 ^ ((group*0x6d2b79f5)&MASK)
    out = bytearray()
    for b in raw:
        s=xs(s)
        out.append(b ^ (s&255))
    return out

def main():
    assert FLAG.startswith('vka{') and FLAG.endswith('}') and len(FLAG.encode('ascii'))==15
    assert len(ROUTE)==40 and all(c in 'wasd' for c in ROUTE)
    rng = random.Random(0x601db311)
    board = [rng.randrange(16) for _ in range(64)]
    seed, acc = 0x6a24f089, 0x572193db
    initial = state = (2,6,1,0x91,acc)
    out = bytearray(struct.pack('<4sBBHII4B',b'ECHO',2,5,8,seed,acc,*state[:4]))
    encoded = bytearray(64)
    for i,b in enumerate(board):
        seed=xs(seed)
        encoded[(17*i+9)&63]=b^(seed&255)
    out.extend(encoded)
    for group in range(5):
        previous = state
        for j in range(8):
            t = group*8+j
            state = tick(state,'wasd'.index(ROUTE[t]),t,board)
        out.extend(mask_record(state_bytes(state),previous,group))
    assert initial != state
    (ROOT/'give/auditorium.rpl').write_bytes(out)
    print('Wrote auditorium.rpl')

if __name__ == '__main__':
    main()
