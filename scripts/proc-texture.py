#!/usr/bin/env python3
"""Deterministic procedural texture generator (AF-039).

Writes a seeded value-noise PNG; identical seeds produce byte-identical files.
"""
import argparse
import hashlib
import random
import sys

from PIL import Image


def value_noise(size, seed, octaves=4):
    rng = random.Random(seed)
    grids = []
    for o in range(octaves):
        n = 4 << o
        grids.append([[rng.random() for _ in range(n + 1)] for _ in range(n + 1)])
    px = []
    for y in range(size):
        for x in range(size):
            value = 0.0
            amp = 1.0
            total = 0.0
            for o, grid in enumerate(grids):
                n = len(grid) - 1
                fx = x / size * n
                fy = y / size * n
                x0, y0 = int(fx), int(fy)
                tx, ty = fx - x0, fy - y0
                v00 = grid[y0][x0]
                v10 = grid[y0][x0 + 1]
                v01 = grid[y0 + 1][x0]
                v11 = grid[y0 + 1][x0 + 1]
                v0 = v00 * (1 - tx) + v10 * tx
                v1 = v01 * (1 - tx) + v11 * tx
                value += (v0 * (1 - ty) + v1 * ty) * amp
                total += amp
                amp *= 0.5
            v = int(255 * value / total)
            px.append((v, v, v, 255))
    img = Image.new("RGBA", (size, size))
    img.putdata(px)
    return img


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("out")
    ap.add_argument("--size", type=int, default=256)
    ap.add_argument("--seed", type=int, default=1)
    ap.add_argument("--octaves", type=int, default=4)
    args = ap.parse_args()
    if args.size < 8 or args.size > 4096:
        print("size must be in [8, 4096]")
        return 1
    img = value_noise(args.size, args.seed, args.octaves)
    img.save(args.out)
    digest = hashlib.sha256(open(args.out, "rb").read()).hexdigest()
    print(f"texture: {args.out} {args.size}x{args.size} sha256={digest}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
