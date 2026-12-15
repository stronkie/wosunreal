// World of Stronkie 2 - Created By Mark Stronks, Stronkie Soft (c) 2026
#include "WoS2GameMode.h"
#include "WoS2ChapterOneWorld.h"

AWoS2GameMode::AWoS2GameMode()
{
	WorldClass = AWoS2ChapterOneWorld::StaticClass();
	StoryFile = TEXT("chapter1.json");
}
