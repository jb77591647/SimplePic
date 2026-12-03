// 多页 PDF 核心层测试（控制台）：pdf_page_count / 按页 load_image / run_op 按页输出命名
// 编译：见 tools/build_pdf_test.py（链 codec + ops + webp，不含 UI）
#include "../src/codec/codec.h"
#include "../src/ops/ops.h"
#include <cstdio>
#include <filesystem>

namespace fs = std::filesystem;

static int fails = 0;
#define CHECK(cond, msg) do { \
    if (cond) { printf("PASS  %s\n", msg); } \
    else { printf("FAIL  %s\n", msg); ++fails; } \
} while (0)

int main() {
    const wchar_t* pdf = L"E:\\TRAE Project\\SimplePic\\tests\\out\\multipage_test.pdf";
    const wchar_t* outdir = L"E:\\TRAE Project\\SimplePic\\tests\\out\\pdfpages_out";
    std::error_code ec;
    fs::create_directories(outdir, ec);
    fs::remove_all(outdir, ec);
    fs::create_directories(outdir, ec);

    int pages = sp::pdf_page_count(pdf);
    printf("pdf_page_count = %d\n", pages);
    CHECK(pages == 2, "pdf_page_count == 2");

    int w1 = 0, h1 = 0, w2 = 0, h2 = 0;
    bool p1 = sp::probe_image(pdf, w1, h1, 1);
    bool p2 = sp::probe_image(pdf, w2, h2, 2);
    printf("page1 %dx%d ok=%d, page2 %dx%d ok=%d\n", w1, h1, p1, w2, h2, p2);
    CHECK(p1 && w1 > 0, "probe page1");
    CHECK(p2 && w2 > 0, "probe page2");
    CHECK(w1 == w2 && h1 == h2, "两页同尺寸（测试图一致）");

    sp::Image img;
    std::string err;
    bool l2 = sp::load_image(pdf, img, &err, 2);
    CHECK(l2 && img.ok(), "load_image page2");
    printf("page2 loaded %dx%d err=%s\n", img.w, img.h, err.c_str());
    if (img.ok()) {
        // 第 2 页是绿色（30,200,30）：采样中心像素验证确实是第 2 页
        int cx = img.w / 2, cy = img.h / 2;
        const uint8_t* px = img.row(cy) + cx * 4;
        printf("center px RGBA = %d,%d,%d,%d\n", px[0], px[1], px[2], px[3]);
        CHECK(px[0] < 100 && px[1] > 120, "page2 中心为绿色（非第 1 页红图）");
    }

    sp::Params p;
    p.module_id = sp::MOD_FORMAT_CONVERT;
    p.out_fmt = 1; // PNG
    auto r2 = sp::run_op(pdf, p, outdir, 2);
    printf("run_op p2 ok=%d out=%ls err=%ls\n", r2.ok, r2.out_path.c_str(), r2.error.c_str());
    CHECK(r2.ok && r2.out_path.find(L"_p2.png") != std::wstring::npos, "run_op page2 输出名含 _p2.png");
    CHECK(fs::exists(fs::path(r2.out_path), ec), "run_op page2 输出文件存在");

    auto r1 = sp::run_op(pdf, p, outdir, 1);
    printf("run_op p1 ok=%d out=%ls\n", r1.ok, r1.out_path.c_str());
    CHECK(r1.ok && r1.out_path.find(L"_p1") == std::wstring::npos, "run_op page1 输出名无后缀");

    // 第 2 页输出内容也应是绿色
    sp::Image back;
    if (sp::load_image(r2.out_path, back)) {
        const uint8_t* px = back.row(back.h / 2) + (back.w / 2) * 4;
        CHECK(px[0] < 100 && px[1] > 120, "page2 输出 PNG 中心为绿色");
    } else {
        CHECK(false, "page2 输出 PNG 可读");
    }

    printf(fails ? "\nRESULT: FAIL (%d)\n" : "\nRESULT: ALL PASS\n", fails);
    return fails ? 1 : 0;
}
