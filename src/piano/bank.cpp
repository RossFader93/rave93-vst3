// SPDX-License-Identifier: GPL-3.0-only
#include "bank.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <fstream>
#include <mutex>
namespace piano {
namespace {
bool readU32(std::istream& f,uint32_t& x){
 unsigned char b[4];if(!f.read(reinterpret_cast<char*>(b),4))return false;
 x=uint32_t(b[0])|(uint32_t(b[1])<<8)|(uint32_t(b[2])<<16)|(uint32_t(b[3])<<24);return true;
}
bool readBank(Bank& out,const std::filesystem::path& dir){
 constexpr unsigned layers[]={8,13,16};
 for(unsigned v=0;v<bankLayerCount;++v){
  const auto path=dir/("RAVE93_Piano_v"+std::to_string(layers[v])+".pcm");
  // Reject absent, truncated, or unreasonable inputs before any large allocations.
  std::error_code ec;auto size=std::filesystem::file_size(path,ec);
  if(ec||size<20||size>40u*1024u*1024u)return false;
  std::ifstream f(path,std::ios::binary);char tag[8];
  uint32_t rate=0,vel=0,count=0;
  if(!f.read(tag,8)||std::memcmp(tag,"R93PCM1",8)!=0||!readU32(f,rate)||!readU32(f,vel)||!readU32(f,count)||
     rate!=bankRate||vel!=layers[v]||count!=bankRootCount)return false;
  for(unsigned j=0;j<count;++j){
   uint32_t root=0,frames=0;
   if(!readU32(f,root)||!readU32(f,frames)||root!=21+3*j||frames<1024||frames>bankRate*6)return false;
   auto& sample=out.data[v][j];sample.root=int(root);
   std::vector<unsigned char> bytes(size_t(frames)*4);
   if(!f.read(reinterpret_cast<char*>(bytes.data()),std::streamsize(bytes.size())))return false;
   sample.pcm.resize(size_t(frames)*2);
   bool nonzero=false;
   for(size_t i=0;i<sample.pcm.size();++i){const uint16_t u=uint16_t(bytes[2*i])|(uint16_t(bytes[2*i+1])<<8);
    const int q=u<32768?int(u):int(u)-65536;sample.pcm[i]=int16_t(q);nonzero|=std::abs(q)>32;}
   if(!nonzero)return false;
  }
  if(f.peek()!=std::istream::traits_type::eof())return false;
 }
 std::array<float,bankRootCount> means{};
 for(unsigned i=0;i<bankRootCount;++i){const auto& x=out.data[2][i].pcm;const auto n=std::min(x.size(),size_t(bankRate/4)*2);double sum=0;
  for(size_t j=0;j<n;++j){const double v=x[j]/32768.;sum+=v*v;}
  means[i]=float(std::sqrt(sum/n));
 }
 auto sorted=means;std::sort(sorted.begin(),sorted.end());float median=(sorted[14]+sorted[15])*.5f;
 // Calibrate from the same central 12 sampled pitches as the approved audition.
 std::array<float,12> middle{};for(unsigned i=0;i<12;++i)middle[i]=means[9+i];
 std::sort(middle.begin(),middle.end());median=(middle[5]+middle[6])*.5f;
 for(unsigned i=0;i<bankRootCount;++i)out.gain[i]=std::clamp(std::pow(median/std::max(means[i],1e-6f),.35f),.7f,1.45f);
 return true;
}
}
std::shared_ptr<const Bank> Bank::load(const std::filesystem::path& directory) noexcept{
 try{
  static std::mutex m;
  static std::weak_ptr<const Bank> cached;
  static std::filesystem::path cachedPath;
  const auto normalized=std::filesystem::weakly_canonical(directory);
  std::lock_guard<std::mutex> guard(m);
  if(normalized==cachedPath)if(auto p=cached.lock())return p;
  auto p=std::make_shared<Bank>();if(!readBank(*p,normalized))return {};
  cachedPath=normalized;cached=p;return p;
 }catch(...){return {};}
}
}
