// Seven-segment glyphs for ASCII 32..127 (bit 0 = segment a ... bit 6 = g, bit 7 = decimal point).
// From "Segmented LED Display - ASCII Library" by David Madison, github.com/dmadison/LED-Segment-ASCII
//
// MIT License. Copyright (c) 2017 David Madison
// Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated
// documentation files (the "Software"), to deal in the Software without restriction, including without limitation the
// rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to
// permit persons to whom the Software is furnished to do so, subject to the following conditions:
// The above copyright notice and this permission notice shall be included in all copies or substantial portions of the
// Software.
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE
// WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR
// COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR
// OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
#pragma once
#include <stdint.h>

const uint8_t SEG7_ASCII[96] = {
  0x00, 0x86, 0x22, 0x7E, 0x6D, 0xD2, 0x46, 0x20,  //  !"#$%&'
  0x29, 0x0B, 0x21, 0x70, 0x10, 0x40, 0x80, 0x52,  // ()*+,-./
  0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07,  // 01234567
  0x7F, 0x6F, 0x09, 0x0D, 0x61, 0x48, 0x43, 0xD3,  // 89:;<=>?
  0x5F, 0x77, 0x7C, 0x39, 0x5E, 0x79, 0x71, 0x3D,  // @ABCDEFG
  0x76, 0x30, 0x1E, 0x75, 0x38, 0x15, 0x37, 0x3F,  // HIJKLMNO
  0x73, 0x6B, 0x33, 0x6D, 0x78, 0x3E, 0x3E, 0x2A,  // PQRSTUVW
  0x76, 0x6E, 0x5B, 0x39, 0x64, 0x0F, 0x23, 0x08,  // XYZ[\\]^_
  0x02, 0x5F, 0x7C, 0x58, 0x5E, 0x7B, 0x71, 0x6F,  // `abcdefg
  0x74, 0x10, 0x0C, 0x75, 0x30, 0x14, 0x54, 0x5C,  // hijklmno
  0x73, 0x67, 0x50, 0x6D, 0x78, 0x1C, 0x1C, 0x14,  // pqrstuvw
  0x76, 0x6E, 0x5B, 0x46, 0x30, 0x70, 0x01, 0x00,  // xyz{|}~
};
