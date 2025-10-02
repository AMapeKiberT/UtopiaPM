//
// Created by nam on 30.09.2025.
//

#include "serialize.h"

#include <iostream>

std::vector<std::string> parse_array(yyjson_val *element) {
    std::vector<std::string> buf;
    yyjson_val *val;
    yyjson_arr_iter iter;
    yyjson_arr_iter_init(element, &iter);
    while ((val = yyjson_arr_iter_next(&iter))) {
        buf.emplace_back(yyjson_get_str(val));
    }
    return buf;
}

Ubuild serialize_ubuild(const std::string& jsonString) {
    yyjson_doc* document = yyjson_read(jsonString.c_str(),jsonString.size(),0);
    auto* root = yyjson_doc_get_root(document);
    auto* name = yyjson_obj_get(root, "name");
    auto* description = yyjson_obj_get(root, "description");
    auto* arch = yyjson_obj_get(root, "arch");
    auto* version = yyjson_obj_get(root, "version");
    auto* repository = yyjson_obj_get(root, "repository");
    auto* url = yyjson_obj_get(root, "url");
    auto* author = yyjson_obj_get(root, "author");
    auto* source = yyjson_obj_get(root, "source");
    auto* type = yyjson_obj_get(root, "type");
    auto* license = yyjson_obj_get(root, "license");
    const auto deps = parse_array(yyjson_obj_get(root, "deps"));
    const auto opt_deps = parse_array(yyjson_obj_get(root, "opt_deps"));
    const auto build_deps = parse_array(yyjson_obj_get(root, "build_deps"));
    const auto build = parse_array(yyjson_obj_get(root, "build"));
    const auto install = parse_array(yyjson_obj_get(root, "install"));
    const auto install_root = parse_array(yyjson_obj_get(root, "install_root"));

    Ubuild newUbuild(
        yyjson_get_str(name),
        yyjson_get_str(description),
        yyjson_get_str(arch),
        yyjson_get_str(version),
        yyjson_get_str(repository),
        yyjson_get_str(url),
        yyjson_get_str(author),
        yyjson_get_str(source),
        yyjson_get_str(type),
        yyjson_get_str(license),
        deps,
        opt_deps,
        build_deps,
        build,
        install,
        install_root
    );
    yyjson_doc_free(document);
    return newUbuild;
}
