#include "store_records.h"
#include "ion/storage.h"
#include <SDL.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <string>
#include <vector>

namespace Ion {
namespace Simulator {
namespace StoreRecords {


/*
 * Files are saved as follow:
 * |Total length| name + extension(ending in /0) + buffer|
 *
 * records.dat is as follow:
 * |checksum| all files|
 *
 */

static std::string filePath() {
  char * prefPath = SDL_GetPrefPath("io.github.upsilon", "upsilon-simulator");
  if (prefPath == nullptr) {
    return std::string();
  }
  std::string path = std::string(prefPath) + "records.dat";
  SDL_free(prefPath);
  return path;
}

static uint64_t computeChecksum(const uint8_t* data, size_t size) {
  uint64_t checksum = 0;
  for (size_t i = 0; i < size; i++) {
    checksum += data[i];
  }
  return checksum;
}

static void append(std::vector<uint8_t>* content, const void* data, size_t size) {
  const uint8_t* bytes = static_cast<const uint8_t*>(data);
  content->insert(content->end(), bytes, bytes + size);
}

void loadRecords() {
  std::string path = filePath();
  if (path.empty()) {
    return;
  }
  printf("Loading records from %s\n", path.c_str());

  //Read all the data
  SDL_RWops * file = SDL_RWFromFile(path.c_str(), "rb");
  if (file == nullptr) {
    return;
  }
  std::vector<uint8_t> content;
  uint8_t chunk[1024];
  size_t chunkSize;
  while ((chunkSize = SDL_RWread(file, chunk, 1, sizeof(chunk))) > 0) {
    append(&content, chunk, chunkSize);
  }
  SDL_RWclose(file);

  //Checking checksum
  uint64_t checksum = 0;
  if (content.size() < sizeof(checksum)) {
    return;
  }
  memcpy(&checksum, content.data(), sizeof(checksum));
  if (checksum != computeChecksum(content.data() + sizeof(checksum), content.size() - sizeof(checksum))) {
    return;
  }

  size_t i = sizeof(checksum);
  uint16_t size;
  while (content.size() - i >= sizeof(size)) {
    memcpy(&size, content.data() + i, sizeof(size));
    i += sizeof(size);
    if (size == 0 || content.size() - i < size) {
      return;
    }
    const char* name = reinterpret_cast<const char *>(content.data() + i);
    const void* nameEnd = memchr(name, 0, size);
    if (nameEnd == nullptr) {
      return;
    }
    size_t nameSize = static_cast<const char *>(nameEnd) - name + 1;
    Ion::Storage::sharedStorage()->createRecordWithFullName(name, content.data() + i + nameSize, size - nameSize, true);
    i += size;
  }
}

void saveRecords() {
  std::string path = filePath();
  if (path.empty()) {
    return;
  }
  printf("Saving records to %s\n", path.c_str());

  Ion::Storage* storage = Ion::Storage::sharedStorage();

  uint64_t checksum = 0;
  std::vector<uint8_t> content(sizeof(checksum));

  int numberOfSprites = storage->numberOfRecords();
  for (int i = 0; i < numberOfSprites; i++) {
    Ion::Storage::Record record = storage->recordAtIndex(i);
    if (record.isNull()) {
      continue;
    }
    const char* name = record.fullName();
    Ion::Storage::Record::Data data = record.value();
    size_t nameSize = strlen(name) + 1;
    size_t totalSize = nameSize + data.size;
    if (totalSize > UINT16_MAX) {
      continue;
    }
    uint16_t size = static_cast<uint16_t>(totalSize);
    append(&content, &size, sizeof(size));
    append(&content, name, nameSize);
    append(&content, data.buffer, data.size);
  }

  checksum = computeChecksum(content.data() + sizeof(checksum), content.size() - sizeof(checksum));
  memcpy(content.data(), &checksum, sizeof(checksum));

  SDL_RWops * file = SDL_RWFromFile(path.c_str(), "wb");
  if (file == nullptr) {
    return;
  }
  SDL_RWwrite(file, content.data(), 1, content.size());
  SDL_RWclose(file);
}

}
}
}
