#pragma once
#include "Types.h"
#include <algorithm>
#include <array>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif
namespace records {
struct Run { long long date=0; int mode=5,won=0,score=0,kills=0,turns=0,hp=0,air=0,waves=0,multi=0,limit=0,damage=0; LootRecord loot; };
inline auto configKey(const GameConfig& c){
 return std::array{c.map_width,c.map_height,c.ratio_wall,c.ratio_water,c.ratio_forest,c.ratio_dirt,c.ratio_ice,c.human_hp,c.initial_stamina,c.pistol_ammo,c.shotgun_ammo,c.bait,c.grenades,c.mines,c.molotovs,c.warp_charges,c.turn_limit,c.count_normal,c.count_fast,c.count_exploding,c.count_vampire,c.count_sick,c.count_corruptor,int(c.spawn_shield),int(c.custom_map_mode),int(c.enable_environment),int(c.fixed_stamina),c.env_prob_clear,c.env_prob_wind,c.env_prob_rain,c.env_prob_clouds,c.env_prob_lightning,c.env_prob_heatwave,c.env_prob_blizzard};
}
inline std::filesystem::path path(){
 const char* home=std::getenv("HOME");
#ifdef _WIN32
 if(const char* app=std::getenv("LOCALAPPDATA"))return std::filesystem::path(app)/"ZomChess"/"records.dat";
 if(!home)home=std::getenv("USERPROFILE");
#elif defined(__APPLE__)
 if(home)return std::filesystem::path(home)/"Library/Application Support/ZomChess/records.dat";
#else
 if(const char* app=std::getenv("XDG_DATA_HOME"))return std::filesystem::path(app)/"zomchess/records.dat";
 if(home)return std::filesystem::path(home)/".local/share/zomchess/records.dat";
#endif
 return std::filesystem::path(home?home:".")/"ZomChess"/"records.dat";
}
struct Medal {const char* en;const char* vi;const char* desc;const char* descVi;long long value,target;};
struct Archive {
 std::vector<Run> runs;
 bool error=false,readFailed=false;
 std::string encode()const{
  std::ostringstream o;o<<"ZC_RECORDS_2\n";
  for(const auto& r:runs){o<<r.date<<' '<<r.mode<<' '<<r.won<<' '<<r.score<<' '<<r.kills<<' '<<r.turns<<' '<<r.hp<<' '<<r.air<<' '<<r.waves<<' '<<r.multi<<' '<<r.limit<<' '<<r.damage;for(int n:r.loot.counts)o<<' '<<n;o<<' '<<r.loot.bestSockStreak<<' '<<r.loot.bestUsefulStreak<<'\n';}
  return o.str();
 }
 bool decode(const std::string& data){
  std::istringstream in(data);std::string magic; if(!(in>>magic)||(magic!="ZC_RECORDS_1"&&magic!="ZC_RECORDS_2"))return false;
  std::vector<Run> temp;Run r;
  while(in>>r.date){
   r.loot={};
   if(!(in>>r.mode>>r.won>>r.score>>r.kills>>r.turns>>r.hp>>r.air>>r.waves>>r.multi>>r.limit>>r.damage)||r.mode<0||r.mode>9||r.won<0||r.won>1||r.kills<0||r.score<0||r.turns<0||r.hp<0||r.air<0||r.waves<0||r.multi<0||r.limit<0||r.damage<0)return false;
   if(magic=="ZC_RECORDS_2"){for(int& n:r.loot.counts)if(!(in>>n)||n<0)return false;if(!(in>>r.loot.bestSockStreak>>r.loot.bestUsefulStreak)||r.loot.bestSockStreak<0||r.loot.bestUsefulStreak<0)return false;}
   temp.push_back(r);
  }
  if(!in.eof())return false;
  runs=std::move(temp);return true;
 }
 void load(){
#ifdef __EMSCRIPTEN__
  char* data=(char*)EM_ASM_PTR({try{var s=localStorage.getItem("zomchess-records");return s?stringToNewUTF8(s):0;}catch(e){return 0;}});
  if(data){readFailed=error=!decode(data);free(data);}
#else
  std::ifstream f(path());if(f){std::ostringstream s;s<<f.rdbuf();readFailed=error=!decode(s.str());}
#endif
 }
 bool save(){
  if(readFailed)return false;
  auto data=encode();
#ifdef __EMSCRIPTEN__
  return !(error=!EM_ASM_INT({try{localStorage.setItem("zomchess-records",UTF8ToString($0));return 1;}catch(e){return 0;}},data.c_str()));
#else
  std::error_code ec;auto p=path();std::filesystem::create_directories(p.parent_path(),ec);
  if(ec){error=true;return false;}
  auto tmp=p;tmp+=".tmp";{std::ofstream f(tmp);f<<data;f.close();if(!f){error=true;return false;}}
  std::filesystem::rename(tmp,p,ec);error=bool(ec);return !error;
#endif
 }
 // Persist an empty archive before replacing the in-memory history.
 bool reset(){
  Archive empty;
  if(!empty.save()){error=true;return false;}
  runs.clear();error=false;readFailed=false;return true;
 }
 std::vector<Medal> medals()const{
  long long narrow=0,clean=0,iron=0,radioFree=0,close=0,huge=0;
  long long kills=0,wins=0,air=0,hard=0,unfair=0,perfect=0,last=0,lone=0,deadline=0,multi=0,waves=0,score=0,fast=0,nightmare=0,loss=0,turns=0,noair=0,all=0;
  bool levels[5]={};
  std::array<long long,10> loot{};
  long long sockStreak=0,usefulStreak=0,rareRun=0,fullSet=0,lootRun=0,sockRun=0;
  auto idx=[](LootType t){return static_cast<size_t>(t);};
  for(const auto& r:runs){
   if(r.mode==5||r.mode==6||r.mode>=8)continue; // custom/import excluded from badges
   long long total=0;bool complete=true;
   for(size_t i=0;i<loot.size();++i){loot[i]+=r.loot.counts[i];total+=r.loot.counts[i];complete&=r.loot.counts[i]>0;}
   fullSet+=complete;lootRun=std::max(lootRun,total);
   sockRun=std::max(sockRun,(long long)r.loot.counts[idx(LootType::Junk)]);
   rareRun=std::max(rareRun,(long long)r.loot.counts[idx(LootType::WarpBolt)]);
   sockStreak=std::max(sockStreak,(long long)r.loot.bestSockStreak);
   usefulStreak=std::max(usefulStreak,(long long)r.loot.bestUsefulStreak);
   kills+=r.kills;air+=r.air;turns+=r.turns;multi=std::max(multi,(long long)r.multi);waves=std::max(waves,(long long)r.waves);score=std::max(score,(long long)r.score);all++;
   if(r.mode==7)continue;
   if(!r.won){loss++;continue;}
   wins++;narrow+=r.hp==1&&r.turns==r.limit;clean+=r.damage==0&&r.air==0;iron+=r.mode>=3&&r.damage==0;radioFree+=r.mode==4&&r.air==0;close+=r.hp<=2;huge+=r.kills>=20;levels[r.mode]=true;hard+=r.mode>=2;unfair+=r.mode==4;nightmare+=r.mode==3;perfect+=r.damage==0;last+=r.hp==1;lone+=r.mode>=2&&r.air==0;deadline+=r.turns==r.limit;fast+=r.turns<=5;noair+=r.air==0;
  }
  long long totalLoot=0;for(auto n:loot)totalLoot+=n;
  int distinct=0;for(bool x:levels)distinct+=x;
  return {
   {"First Blood","Chiến công đầu","Eliminate 1 zombie","Hạ 1 zombie",kills,1},
   {"Grave Digger","Người đào mộ","Eliminate 100 zombies","Hạ 100 zombie",kills,100},
   {"Exterminator","Kẻ diệt zombie","Eliminate 1,000 zombies","Hạ 1.000 zombie",kills,1000},
   {"Empty City","Thành phố trống","Eliminate 10,000 zombies","Hạ 10.000 zombie",kills,10000},
   {"First Victory","Chiến thắng đầu","Win 1 operation","Thắng 1 trận",wins,1},
   {"Veteran","Cựu binh","Win 100 operations","Thắng 100 trận",wins,100},
   {"Hard Boiled","Thép tôi","Win 10 Hard or higher games","Thắng 10 trận Khó trở lên",hard,10},
   {"Night Walker","Kẻ đi trong đêm","Win Nightmare","Thắng Ác mộng",nightmare,1},
   {"Against All Odds","Vượt nghịch cảnh","Win Unfair","Thắng Bất công",unfair,1},
   {"Master Tactician","Bậc thầy chiến thuật","Win all five difficulties","Thắng đủ năm độ khó",distinct,5},
   {"Untouchable","Bất khả xâm phạm","Win without taking damage","Thắng không chịu sát thương",perfect,1},
   {"Last Breath","Hơi thở cuối","Win with 1 HP","Thắng với 1 HP",last,1},
   {"Lone Wolf","Sói đơn độc","Win Hard or higher without airstrikes","Thắng Khó trở lên không gọi không kích",lone,1},
   {"Silent Radio","Bộ đàm im lặng","Win 25 games without airstrikes","Thắng 25 trận không gọi không kích",noair,25},
   {"Every Move Matters","Mỗi bước đều quan trọng","Win on the final allowed turn","Thắng đúng lượt cuối",deadline,1},
   {"Blitz","Thần tốc","Win within 5 turns","Thắng trong 5 lượt",fast,1},
   {"Inferno","Hỏa ngục","Reach a 5-kill combo","Đạt chuỗi hạ 5 zombie",multi,5},
   {"Godlike","Vô địch","Reach a 9-kill combo","Đạt chuỗi hạ 9 zombie",multi,9},
   {"Last Survivor","Người sống sót cuối cùng","Clear 10 survival waves","Vượt 10 đợt sinh tồn",waves,10},
   {"Beyond the Horizon","Bên kia chân trời","Clear 20 survival waves","Vượt 20 đợt sinh tồn",waves,20},
   {"Radio Operator","Điện báo viên","Call 50 airstrikes","Gọi 50 lần không kích",air,50},
   {"Never Give Up","Không bỏ cuộc","Finish 100 ranked runs","Hoàn tất 100 trận tính hạng",all,100},
   {"Long War","Cuộc chiến dài","Play 1,000 turns","Chơi 1.000 lượt",turns,1000},
   {"Come Back Stronger","Trở lại mạnh hơn","Finish 25 defeats","Hoàn tất 25 trận thua",loss,25},
   {"High Roller","Điểm vàng","Score 3,000 in one run","Đạt 3.000 điểm một trận",score,3000},
   {"One Heartbeat","Một nhịp tim","Win on the last turn with 1 HP","Thắng lượt cuối với 1 HP",narrow,1},
   {"Ghost Protocol","Chiến dịch bóng ma","Win without damage or airstrikes","Thắng không mất máu và không gọi không kích",clean,1},
   {"Iron Will","Ý chí thép","Win Nightmare or Unfair without damage","Thắng Ác mộng hoặc Bất công không mất máu",iron,1},
   {"No Rescue","Không cứu viện","Win Unfair without airstrikes","Thắng Bất công không gọi không kích",radioFree,1},
   {"Clutch","Thoát hiểm","Win 10 games with at most 2 HP","Thắng 10 trận với tối đa 2 HP",close,10},
   {"Crowd Control","Kiểm soát đám đông","Win 10 games with at least 20 kills","Thắng 10 trận hạ ít nhất 20 zombie",huge,10},
   {"Scavenger","Người nhặt nhạnh","Collect 50 loot drops","Nhặt 50 vật phẩm",totalLoot,50},
   {"Supply Runner","Người tiếp tế","Collect 500 loot drops","Nhặt 500 vật phẩm",totalLoot,500},
   {"Nothing Left Behind","Không bỏ sót","Collect 2,000 loot drops","Nhặt 2.000 vật phẩm",totalLoot,2000},
   {"Loot Goblin","Thợ săn đồ","Collect 20 drops in one run","Nhặt 20 vật phẩm trong một trận",lootRun,20},
   {"Sock Collector","Nhà sưu tập vớ","Collect 100 old socks","Nhặt 100 chiếc vớ cũ",loot[idx(LootType::Junk)],100},
   {"Laundry Day","Ngày giặt đồ","Collect 500 old socks","Nhặt 500 chiếc vớ cũ",loot[idx(LootType::Junk)],500},
   {"Wrong Drawer","Mở nhầm ngăn tủ","Find 5 socks consecutively","Nhặt 5 chiếc vớ liên tiếp",sockStreak,5},
   {"Curse of the Sock","Lời nguyền chiếc vớ","Find 8 socks consecutively","Nhặt 8 chiếc vớ liên tiếp",sockStreak,8},
   {"Sock Apocalypse","Tận thế toàn vớ","Find 15 socks in one run","Nhặt 15 chiếc vớ trong một trận",sockRun,15},
   {"Lucky Streak","Vận may liên tiếp","Find 8 useful drops consecutively","Nhặt 8 vật phẩm hữu ích liên tiếp",usefulStreak,8},
   {"Rift Lottery","Trúng số không gian","Find a rare warp bolt","Nhặt 1 đạn dịch chuyển hiếm",loot[idx(LootType::WarpBolt)],1},
   {"Double Jackpot","Trúng số kép","Find 2 warp bolts in one run","Nhặt 2 đạn dịch chuyển trong một trận",rareRun,2},
   {"Rift Collector","Nhà sưu tập khe nứt","Collect 10 warp bolts","Nhặt 10 đạn dịch chuyển",loot[idx(LootType::WarpBolt)],10},
   {"Field Medic","Quân y chiến trường","Collect 50 health potions","Nhặt 50 bình máu",loot[idx(LootType::HealthPotion)],50},
   {"Second Wind","Hồi sức","Collect 50 stamina potions","Nhặt 50 bình thể lực",loot[idx(LootType::StaminaPotion)],50},
   {"Ammo Hoarder","Kho đạn di động","Collect 200 ammo drops","Nhặt 200 vật phẩm đạn súng",loot[idx(LootType::PistolAmmo)]+loot[idx(LootType::ShotgunAmmo)],200},
   {"Demolition Supplies","Kho chất nổ","Collect 100 explosive drops","Nhặt 100 lựu đạn, bom xăng hoặc mìn",loot[idx(LootType::Grenade)]+loot[idx(LootType::Molotov)]+loot[idx(LootType::Mine)],100},
   {"Butcher's Basket","Giỏ thịt","Collect 50 bait drops","Nhặt 50 miếng mồi",loot[idx(LootType::Bait)],50},
   {"Full Collection","Bộ sưu tập hoàn chỉnh","Find all 10 loot types in one run","Nhặt đủ 10 loại vật phẩm trong một trận",fullSet,1}
  };
 }
};
}
