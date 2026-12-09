#include "store_sprite.h"
#include <ion/storage.h>
#include <SDL.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <string>
#include <vector>

namespace Ion {
namespace Simulator {
namespace StoreSprite {


/*
 * Sprites are saved as follow:
 * |name size| pixels length| name + pixels|
 *
 * Sprites data is:
 * |checksum| all sprites|
 */
static constexpr const char * k_extension = "spr";
static constexpr const char * k_unnamedSprite = ".spr";

static std::string filePath() {
  char * prefPath = SDL_GetPrefPath("io.github.upsilon", "upsilon-simulator");
  if (prefPath == nullptr) {
    return std::string();
  }
  std::string path = std::string(prefPath) + "sprite.dat";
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

void loadSprite() {
  std::string path = filePath();
  if (path.empty()) {
    return;
  }
  printf("Loading from %s\n", path.c_str());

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
  uint16_t sizes[2];
  while (content.size() - i >= sizeof(sizes)) {
    memcpy(sizes, content.data() + i, sizeof(sizes));
    i += sizeof(sizes);
    if (sizes[0] == 0 || content.size() - i < static_cast<size_t>(sizes[0]) + sizes[1]) {
      return;
    }
    const char* name = reinterpret_cast<const char *>(content.data() + i);
    if (name[sizes[0] - 1] != 0) {
      return;
    }
    Ion::Storage::sharedStorage()->createRecordWithFullName(name, content.data() + i + sizes[0], sizes[1], true);
    i += sizes[0] + sizes[1];
  }
}

void saveSprite() {
  std::string path = filePath();
  if (path.empty()) {
    return;
  }
  printf("Saving to %s\n", path.c_str());

  Ion::Storage* storage = Ion::Storage::sharedStorage();

  uint64_t checksum = 0;
  std::vector<uint8_t> content(sizeof(checksum));

  int numberOfSprites = storage->numberOfRecordsWithExtension(k_extension);
  for (int i = 0; i < numberOfSprites; i++) {
    Ion::Storage::Record record = storage->recordWithExtensionAtIndex(k_extension, i);
    if (record.isNull()) {
      continue;
    }
    const char* name = record.fullName();
    if (strcmp(name, k_unnamedSprite) == 0) {
      continue;
    }
    Ion::Storage::Record::Data data = record.value();
    uint16_t sizes[2] = {static_cast<uint16_t>(strlen(name) + 1), static_cast<uint16_t>(data.size)};
    append(&content, sizes, sizeof(sizes));
    append(&content, name, sizes[0]);
    append(&content, data.buffer, sizes[1]);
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
