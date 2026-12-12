#include "Animation/PointDefinition.h"

#include "TLogger.h"
#include "beatsaber-hook/shared/rapidjson/include/rapidjson/stringbuffer.h"
#include "beatsaber-hook/shared/rapidjson/include/rapidjson/writer.h"

namespace {
struct PointDefinitionDeleter {
  void operator()(Tracks::ffi::BasePointDefinition const* ptr) const noexcept {
    Tracks::ffi::base_point_definition_free(const_cast<Tracks::ffi::BasePointDefinition*>(ptr));
  }
};
} // namespace

std::optional<PointDefinitionW>
PointDefinitionW::Parse(rapidjson::Value const& value, Tracks::ffi::WrapBaseValueType type,
                        std::shared_ptr<TracksAD::BaseProviderContextW> baseProviderContext) {
  if (!baseProviderContext) return std::nullopt;

  // tracks-rs parses JSON text directly, so serialize instead of mirroring the DOM through the FFI.
  rapidjson::StringBuffer buffer;
  rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
  if (!value.Accept(writer)) {
    TLogger::Logger.error("Failed to serialize point definition");
    return std::nullopt;
  }

  auto* pointDefinition =
      Tracks::ffi::tracks_make_base_point_definition_from_json(buffer.GetString(), type, baseProviderContext->get());
  if (!pointDefinition) {
    TLogger::Logger.error("Failed to parse point definition {}: {}", buffer.GetString(),
                          TracksAD::TakeLastError().value_or("unknown error"));
    return std::nullopt;
  }

  return PointDefinitionW(std::shared_ptr<Tracks::ffi::BasePointDefinition const>(pointDefinition, PointDefinitionDeleter()),
                          std::move(baseProviderContext));
}

void PointDefinitionManager::AddPoint(std::string const& pointDataName, rapidjson::Value const& pointData) {
  if (!this->pointData.try_emplace(pointDataName, &pointData).second) {
    TLogger::Logger.error("Duplicate point definition name, {} could not be registered!", pointDataName);
  }
}
