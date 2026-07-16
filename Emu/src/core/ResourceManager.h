#pragma once

#include <memory>
#include <stdexcept>
#include <string>
#include <unordered_map>

template <typename Resource>
class ResourceManager
{
public:
    // 加载成功后以字符串编号缓存资源，避免同一资源被重复创建。
    Resource& load(const std::string& id, const std::string& filename)
    {
        auto resource = std::make_unique<Resource>();

        if (!resource->loadFromFile(filename))
        {
            throw std::runtime_error("Failed to load resource: " + filename);
        }

        // 在转移 unique_ptr 所有权前保留资源地址，用于返回引用。
        auto* raw = resource.get();
        resources[id] = std::move(resource);

        return *raw;
    }

    Resource& get(const std::string& id)
    {
        return *resources.at(id);
    }

    const Resource& get(const std::string& id) const
    {
        return *resources.at(id);
    }

private:
    // 管理器独占资源生命周期，外部只通过引用访问。
    std::unordered_map<std::string, std::unique_ptr<Resource>> resources;
};
