#ifndef EASI_LUAMAP_H
#define EASI_LUAMAP_H

#ifdef EASI_USE_LUA
#include "easi/component/Map.h"
#include "easi/util/Matrix.h"

#include <map>
#include <mutex>
#include <set>
#include <string>
#include <vector>

// Forward declaration to avoid including all Lua headers
struct lua_State;

namespace easi {
/**
 * Calls a function f(x) in Lua for every point. x is one table for all points of a thread, whose
 * entries are replaced before each call.
 */
class LuaMap : public Map {
  public:
  void setMap(const std::set<std::string>& in,
              const std::set<std::string>& returns,
              const std::string& function);

  ~LuaMap() override;

  protected:
  Matrix<double> map(Matrix<double>& x) override;

  private:
  void executeLuaFunction(const Matrix<double>& x, Matrix<double>& y);

  // A Lua state runs one function at a time. Every thread takes one that no other thread has, and
  // gives it back when it is done; so several threads may evaluate the map at once, whether they
  // belong to one parallel region, to several ones, or to none.
  lua_State* takeState();
  void giveBackState(lua_State* luaState);

  std::string function;
  std::vector<std::string> idxToInputName;
  std::vector<std::string> idxToOutputName;
  std::mutex idleStatesMutex;
  std::vector<lua_State*> idleStates;
};

} // namespace easi

#endif // EASI_USE_LUA

#endif
