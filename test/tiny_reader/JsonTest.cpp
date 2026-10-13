#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstring>

#include "src/activities/child/TinyStoryJson.h"
int main() {
  TinyStoryJson parser;
  TinyStory::Metadata metadata;
  TinyStory::Page page;
  const char* valid = R"({"version":1,"id":"gabriel","revision":1,"title":"Gabriel","art":"gabriel","pages":6})";
  char input[1025];
  for (int i = 0; i < 1000; ++i) {
    strcpy(input, valid);
    assert(parser.parseMetadata(input, strlen(input), "gabriel", metadata));
    strcpy(input, R"({"text":"Gabriel has a ball.","scene":"ball"})");
    assert(parser.parsePage(input, strlen(input), page) && page.scene == 1);
  }
  strcpy(input, valid);
  assert(!parser.parseMetadata(input, strlen(input), "other", metadata));
  for (const char* invalid :
       {R"({"text":"ok","scene":false})", R"({"text":"ok","image":"../x.bmp"})", R"({"text":"ok","image":1})",
        R"({"text":"ok","scene":"oops"})", R"({"text":""})", "[1]", "{"}) {
    strcpy(input, invalid);
    assert(!parser.parsePage(input, strlen(input), page));
  }
}
