#include "zxing_scanner.hpp"

#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>
#include <cstring>

#include "ReadBarcode.h"

using namespace godot;

void ZXingScanner::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_format_filter", "formats"), &ZXingScanner::set_format_filter);
    ClassDB::bind_method(D_METHOD("get_format_filter"), &ZXingScanner::get_format_filter);
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "format_filter"), "set_format_filter", "get_format_filter");

    ClassDB::bind_method(D_METHOD("set_try_harder", "enabled"), &ZXingScanner::set_try_harder);
    ClassDB::bind_method(D_METHOD("get_try_harder"), &ZXingScanner::get_try_harder);
    ADD_PROPERTY(PropertyInfo(Variant::BOOL, "try_harder"), "set_try_harder", "get_try_harder");

    ClassDB::bind_method(D_METHOD("set_try_rotate", "enabled"), &ZXingScanner::set_try_rotate);
    ClassDB::bind_method(D_METHOD("get_try_rotate"), &ZXingScanner::get_try_rotate);
    ADD_PROPERTY(PropertyInfo(Variant::BOOL, "try_rotate"), "set_try_rotate", "get_try_rotate");

    ClassDB::bind_method(D_METHOD("set_try_invert", "enabled"), &ZXingScanner::set_try_invert);
    ClassDB::bind_method(D_METHOD("get_try_invert"), &ZXingScanner::get_try_invert);
    ADD_PROPERTY(PropertyInfo(Variant::BOOL, "try_invert"), "set_try_invert", "get_try_invert");

    ClassDB::bind_method(D_METHOD("set_pure_barcode", "enabled"), &ZXingScanner::set_pure_barcode);
    ClassDB::bind_method(D_METHOD("get_pure_barcode"), &ZXingScanner::get_pure_barcode);
    ADD_PROPERTY(PropertyInfo(Variant::BOOL, "pure_barcode"), "set_pure_barcode", "get_pure_barcode");

    ClassDB::bind_method(D_METHOD("scan_image", "image", "region"), &ZXingScanner::scan_image, DEFVAL(Rect2i()));
    ClassDB::bind_method(D_METHOD("scan_buffer", "buffer", "width", "height", "format", "region"), &ZXingScanner::scan_buffer, DEFVAL(Rect2i()));
}

void ZXingScanner::set_format_filter(const String &p_formats) { format_filter = p_formats; }
String ZXingScanner::get_format_filter() const { return format_filter; }

void ZXingScanner::set_try_harder(bool p_enabled) { try_harder = p_enabled; }
bool ZXingScanner::get_try_harder() const { return try_harder; }

void ZXingScanner::set_try_rotate(bool p_enabled) { try_rotate = p_enabled; }
bool ZXingScanner::get_try_rotate() const { return try_rotate; }

void ZXingScanner::set_try_invert(bool p_enabled) { try_invert = p_enabled; }
bool ZXingScanner::get_try_invert() const { return try_invert; }

void ZXingScanner::set_pure_barcode(bool p_enabled) { pure_barcode = p_enabled; }
bool ZXingScanner::get_pure_barcode() const { return pure_barcode; }

static ZXing::ImageFormat to_zxing_format(Image::Format p_format, int &r_channels) {
    switch (p_format) {
        case Image::FORMAT_L8:
            r_channels = 1;
            return ZXing::ImageFormat::Lum;
        case Image::FORMAT_RGB8:
            r_channels = 3;
            return ZXing::ImageFormat::RGB;
        case Image::FORMAT_RGBA8:
            r_channels = 4;
            return ZXing::ImageFormat::RGBA;
        default:
            r_channels = 0;
            return ZXing::ImageFormat::None;
    }
}

static bool resolve_roi(const uint8_t *p_base, int p_width, int p_height, int p_channels, const Rect2i &p_region,
                        const uint8_t *&r_ptr, int &r_w, int &r_h, int &r_row_stride) {
    r_row_stride = p_width * p_channels;
    if (!p_region.has_area()) {
        r_ptr = p_base;
        r_w = p_width;
        r_h = p_height;
        return true;
    }

    Rect2i clipped = Rect2i(0, 0, p_width, p_height).intersection(p_region);
    if (!clipped.has_area()) {
        return false;
    }

    r_ptr = p_base + (clipped.position.y * r_row_stride) + (clipped.position.x * p_channels);
    r_w = clipped.size.x;
    r_h = clipped.size.y;

    return true;
}

PackedByteArray ZXingScanner::_decode_bytes(const uint8_t *p_data, int p_width, int p_height, int p_row_stride, int p_pix_stride, int p_zxing_fmt) const {
    PackedByteArray result;
    auto zxing_fmt = static_cast<ZXing::ImageFormat>(p_zxing_fmt);
    if (!p_data || p_width <= 0 || p_height <= 0 || zxing_fmt == ZXing::ImageFormat::None) {
        return result;
    }

    ZXing::ImageView image_view(p_data, p_width, p_height, zxing_fmt, p_row_stride, p_pix_stride);

    ZXing::ReaderOptions options;
    options.setTryHarder(try_harder);
    options.setTryRotate(try_rotate);
    options.setTryInvert(try_invert);
    options.setIsPure(pure_barcode);
    options.setTextMode(ZXing::TextMode::Plain);

    if (!format_filter.is_empty()) {
        options.setFormats(ZXing::BarcodeFormatsFromString(format_filter.utf8().get_data()));
    }

    auto barcode = ZXing::ReadBarcode(image_view, options);
    if (!barcode.isValid()) {
        return result;
    }

    const auto &raw_bytes = barcode.bytes();
    if (!raw_bytes.empty()) {
        result.resize(raw_bytes.size());
        std::memcpy(result.ptrw(), raw_bytes.data(), raw_bytes.size());
    }

    return result;
}

PackedByteArray ZXingScanner::scan_image(const Ref<Image> &p_image, const Rect2i &p_region) const {
    if (p_image.is_null()) {
        return PackedByteArray();
    }

    Ref<Image> img = p_image;
    int channels = 0;
    ZXing::ImageFormat zxing_fmt = to_zxing_format(img->get_format(), channels);

    if (zxing_fmt == ZXing::ImageFormat::None) {
        img = p_image->duplicate();
        if (img->is_compressed()) {
            img->decompress();
        }
        img->convert(Image::FORMAT_RGBA8);
        zxing_fmt = ZXing::ImageFormat::RGBA;
        channels = 4;
    }

    PackedByteArray data = img->get_data();
    const uint8_t *roi_ptr = nullptr;
    int roi_w = 0, roi_h = 0, row_stride = 0;

    if (!resolve_roi(data.ptr(), img->get_width(), img->get_height(), channels, p_region, roi_ptr, roi_w, roi_h, row_stride)) {
        return PackedByteArray();
    }

    return _decode_bytes(roi_ptr, roi_w, roi_h, row_stride, channels, static_cast<int>(zxing_fmt));
}

PackedByteArray ZXingScanner::scan_buffer(const PackedByteArray &p_buffer, int p_width, int p_height, Image::Format p_format, const Rect2i &p_region) const {
    if (p_buffer.is_empty() || p_width <= 0 || p_height <= 0) {
        return PackedByteArray();
    }

    int channels = 0;
    ZXing::ImageFormat zxing_fmt = to_zxing_format(p_format, channels);
    if (zxing_fmt == ZXing::ImageFormat::None) {
        UtilityFunctions::push_error("scan_buffer requires FORMAT_L8, FORMAT_RGB8, or FORMAT_RGBA8.");
        return PackedByteArray();
    }

    if (p_buffer.size() < static_cast<int64_t>(p_width) * p_height * channels) {
        UtilityFunctions::push_error("scan_buffer buffer is smalelr than width * height * channels.");
        return PackedByteArray();
    }

    const uint8_t *roi_ptr = nullptr;
    int roi_w = 0, roi_h = 0, row_stride = 0;

    if (!resolve_roi(p_buffer.ptr(), p_width, p_height, channels, p_region, roi_ptr, roi_w, roi_h, row_stride)) {
        return PackedByteArray();
    }

    return _decode_bytes(roi_ptr, roi_w, roi_h, row_stride, channels, static_cast<int>(zxing_fmt));
}