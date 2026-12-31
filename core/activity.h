#pragma once
#include <cstdint>

struct Game;
struct Input;

namespace activity {

enum Tier : uint8_t { Mundane = 0, Common = 1, Fun = 2, Uncommon = 3 };

enum Kind : uint8_t {
  // Mundane / daily (0..17)
  GroceryShop = 0,
  BusRide,
  Library,
  Laundry,
  PostOffice,
  CoffeeBreak,
  OpenSmileBox,
  ReceiveMail,
  SendPostcards,
  WorkOnPC,
  MakeWebsite,
  MakePCPictures,
  Gardening,
  CutLawn,
  ChopTree,
  WatchBirds,
  MessageBottle,
  FleaMarket,
  // Common / out & about & crafts (18..35)
  Sightseeing,
  Museum,
  Church,
  ParkWalk,
  Cinema,
  FarmersMarket,
  RecordShop,
  WearBandTee,
  Painting,
  Sculpting,
  Campfire,
  Camping,
  Hiking,
  Sunbathing,
  Snorkeling,
  Astronomy,
  BotanicalGarden,
  Aquarium,
  // Fun / social / tech & hobbies (36..53)
  PoolParty,
  Snowboarding,
  TargetRange,
  Casino,
  Bowling,
  Karaoke,
  ConcertAutograph,
  BuildRobot,
  BuildComputer,
  SolderElectronics,
  FlyRCPlane,
  DriveRCCar,
  Paragliding,
  FlyAirplane,
  QuantumPhysics,
  JazzClub,
  Planetarium,
  HotAirBalloon,
  // Uncommon / world travel, 7 wonders & VIP encounters (54..71)
  MeetPope,
  MeetDalaiLama,
  MeetUSPresident,
  MeetElonMusk,
  VisitGreenwich,
  VisitHawaii,
  VisitJapan,
  VisitChina,
  VisitSpain,
  VisitFrance,
  VisitItaly,
  VisitPortugal,
  VisitGermany,
  VisitGreece,
  VisitEgypt,
  Visit7Wonders,
  VisitMachuPicchu,
  VisitTajMahal,
  COUNT
};

struct Info {
  const char *name;       // short display title (<= 16 chars)
  const char *note;       // short away/diary note (<= 16 chars)
  Tier tier;
  int8_t fun_delta;       // negative reduces boredom (good)
  int8_t energy_delta;    // positive drains a bit of energy
  uint8_t shells;         // optional bonus shells (0..3)
};

struct State {
  uint8_t kind = GroceryShop;
  float t = 0.f;
  float action_t = 0.f;
  uint8_t hits = 0;
};

const Info &info(uint8_t kind);
uint8_t pick(uint32_t &rng, int hour);  // weighted pick across all 72 activities
void enter(Game &g, uint8_t kind);
bool update(Game &g, const Input &in, float dt, bool a, bool b, bool c);

}  // namespace activity
