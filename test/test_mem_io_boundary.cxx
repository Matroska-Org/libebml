// Copyright © 2026 Hamdy Abou El Anein.
// SPDX-License-Identifier: ISC

#include <ebml/MemIOCallback.h>

int main() {
  libebml::MemIOCallback io(8);
  const char bytes[] = "ABCD";
  char out = 0;
  if (io.write(bytes, 4) != 4)
    return 1;

  io.setFilePointer(1, libebml::seek_end);
  if (io.read(&out, 1) != 0)
    return 2;

  io.setFilePointer(-1, libebml::seek_beginning);
  if (io.read(&out, 1) != 0)
    return 3;

  io.setFilePointer(0, libebml::seek_beginning);
  if (io.read(&out, 1) != 1 || out != 'A')
    return 4;
}
