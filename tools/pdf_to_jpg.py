#!/usr/bin/env python3
"""Render a PDF into numbered, reader-ready JPEG pages."""
from __future__ import annotations
import argparse
from pathlib import Path
import fitz
from PIL import Image


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("pdf", type=Path)
    parser.add_argument("--output", type=Path, default=Path("BOOKS/Book"))
    parser.add_argument("--width", type=int, default=960)
    parser.add_argument("--height", type=int, default=1280)
    parser.add_argument("--quality", type=int, default=88)
    args = parser.parse_args()

    if not args.pdf.is_file():
        parser.error(f"PDF not found: {args.pdf}")
    if args.width < 240 or args.height < 320:
        parser.error("Output dimensions must be at least 240x320")

    args.output.mkdir(parents=True, exist_ok=True)
    doc = fitz.open(args.pdf)
    if doc.page_count == 0:
        parser.error("PDF contains no pages")

    for index, page in enumerate(doc, start=1):
        rect = page.rect
        scale = min(args.width / rect.width, args.height / rect.height)
        pix = page.get_pixmap(matrix=fitz.Matrix(scale, scale), alpha=False, colorspace=fitz.csRGB)
        image = Image.frombytes("RGB", (pix.width, pix.height), pix.samples)
        canvas = Image.new("RGB", (args.width, args.height), "white")
        x = (args.width - image.width) // 2
        y = (args.height - image.height) // 2
        canvas.paste(image, (x, y))
        output_file = args.output / f"{index:04d}.jpg"
        canvas.save(output_file, "JPEG", quality=args.quality, optimize=True)
        print(f"[{index}/{doc.page_count}] {output_file}")

    print(f"Done: {doc.page_count} pages -> {args.output}")


if __name__ == "__main__":
    main()
