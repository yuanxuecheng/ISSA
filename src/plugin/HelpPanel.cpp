#include "HelpPanel.h"
#include "UiFonts.h"

namespace ssa {
namespace {

const char* kHelpText = R"TXT(ISA · Immersive Surround Analyser        说明书 v0.9

一、它是什么
ISA 用来"看"多声道节目的声场。它不改变声音，只把 5.1 / 5.1.4 / 7.1 / 7.1.2 / 7.1.4 总线上的
电平分布、声像重心、幻象源位置和相邻声道相位关系，同时画在一张平面图上。
默认视图是方角房形式；所有图形都锚在固定参考水印上，点的位置可直接读成 dB。
不做 K 加权、不做 BS.2051 声道加权、不做时间积分 —— 显示的就是当前这一块。

二、界面分区
  顶部   控制面板：ISA 标识 + 形状 3 键 + 相关性 3 键 + 校准电平 2 键
  中部   声场可视化区（三形态之一）
  底部   仿真 LED 读数窗：中层 SPL / 上层 SPL / DMI / PSI
三段等宽：控制面板宽度 = 方角房墙角跨度 = 读数窗宽度。
中层（bed）青色，上层（height）橙色，两层画在同一个空间里，靠颜色区分。
出厂默认：方角房 / 独立 / -20 dBFS。

三、形状（三空间形态，一次只显示一种）
  ■ 方角房  方形房间。中层 L/R/Ls/Rs 落 45° 对角线，侧环绕 Lss/Rss 落 90° 轴线，
            C 在正前中轴；上层四只也落 45°/135° 对角线。等电平轮廓是正方形。
  ● 极坐标  真实方位角 + 对数电平半径，配 4 圈"年轮"参考圆（-45 / -30 / -15 / 0 dB）
            与 30° 辐条，便于把结果和标准圆直接比对。
  ⬡ 多边形  房间形状随声道数生长：5.1 → 四条边 + 屋顶，7.1 → 正六边形 + 屋顶。
            C 就是屋顶顶点：C 有信号则屋顶顶起，C 与左右等电平时高度与左右齐平，
            C 无信号时塌成倒三角，房间由 L–R 连线封口（与相邻边同色同粗同线型）。

四、相关性（相邻声道相位关系，同一组数三种画法）
  曲线   连线换成二次曲线：相关 > 0 外凸，< 0 内凹，0 为直线。
  折线   连线在中点折弯：+1 时正方形恰好折成正八边形，-1 时对称内凹。
  独立   连线保持直线，改在紧贴固定房间框线的内侧、对应两只扬声器的位置画双向系数条，
         量程 -1 … +1，上端 +1、下端 -1。表跟固定框线走，不跟可视化点走。
色带：+0.75…+1 浅绿 | +0.10…+0.75 绿 | -0.10…+0.10 白 | -0.75…-0.10 黄 | -1…-0.75 红

五、校准电平
两档跷跷板开关，左 -18、右 -20，扳到哪侧就是哪一档。只决定方角房里校准水印落在哪个半径，
不参与任何 DSP 计算：r_cal = (60 + cal) / 60，即 -18 → 0.70，-20 → 0.667。
满刻度水印 r = 1.0。满刻度信号的点正好落在满刻度水印上，校准电平信号正好落在校准水印上。
该设置暂不写入工程，重开回到 -20。

六、电平怎么变成半径
  x_rms = sqrt( (1/N) · Σ x²[n] )                当前音频块的 RMS
  L     = 20 · log10( x_rms )                    参考满刻度 RMS = 1.0
  r     = clamp( (L + 60) / 60 , 0 , 1 )         对数映射，-60 dBFS → 圆心，0 → 外框
例：-6 dBFS → 0.90，-18 dBFS → 0.70，-60 dBFS 以下贴圆心。
显示层带快起慢落（上升 0.55 / 下降 0.10，30 Hz），表针不闪。
口径注意：0 dBFS 指 RMS = 1.0；满幅正弦 RMS = 0.707，读数就是 -3.0 dB，属正常。

七、底部四组读数（重点）
1) 中层 SPL / 上层 SPL
   含义：该层所有声道在当前块内的总能量，折算为相对 0 dBFS 的 dB 值。
         回答"这一层整体多响"，不是"最响那只多响"。
   计算：P = Σ_i ( (1/N) · Σ_n x_i²[n] )
         L = 20·log10( sqrt(P) ) = 10·log10( P )
         全静音 P = 0 → -144 dB，界面显示 -inf。
   要点：· 是功率和，不是取最大值。多只 -30 dBFS 的声道会合成约 -19 dB。
         · 包含 LFE，且不加任何权重（无 BS.2051 加权、无 K 加权），不能当合规响度用。
         · 单位写作 dB，实际参考是数字满刻度，等价 dBFS。
         · 用途：判断某层是否真静音/有无内容；比较中层与上层的能量配比。

2) DMI（Dominance Indicator，主导方向）
   含义：以最响声道为标尺归一化后的能量重心方向。读"偏向哪边"，不读"多响"。
   计算：Sx = Σ x_rms,i · sin θi      Sy = Σ x_rms,i · cos θi      M = max( x_rms,i )
         DMI = ( clamp(Sx/M, -1, 1) , clamp(Sy/M, -1, 1) )
         θ 为配置方位角（0° 正前，顺时针为正）；x 右正、y 前正。
   读法：· 单只满电平 C → 0.00 1.00；单只满电平 R → 0.50 0.87。
         · L 与 R 等电平时 y = 2cos30° = 1.73，被钳到 1.00：多声道齐响时只看方向比例。
         · 全静音 → 0.00 0.00。
         · 当前显示中层；上层同名字段已算出，尚未上图。

3) PSI（Phantom Source Indicator，幻象源）
   含义：左右成对声道之间的幻象源位置与宽度，只衡量左右一维。
   计算：p = ( x_rms,R - x_rms,L ) / ( x_rms,L + x_rms,R )    范围 -1 … +1
         w = 1 - |p|
         对该层所有有效配对取算术平均（静音对跳过）：
         PSI.position = mean(p)      PSI.width = mean(w)
   配对：5.1 / 5.1.4 中层  L–R、Ls–Rs
         7.1 / 7.1.2 / 7.1.4 中层  L–R、Lss–Rss、Lsr–Rsr
         上层 5.1.4 / 7.1.4  Tfl–Tfr、Trl–Trr；7.1.2  Tsl–Tsr
   读法：position -1.00 全左、0.00 居中、+1.00 全右；
         width 1.00 两声道等电平（最宽），0.00 完全倒向一侧（塌成实声像）。
         不含前后与高度信息；界面当前只显示中层。

4) 相关系数（不在读数窗，是"相关性"开关画出来的那组数）
   ρ = Σ x_L[n]·x_R[n] / sqrt( Σ x_L²[n] · Σ x_R²[n] )    范围 -1 … +1
   零延迟块内相关；任一侧块能量 < 1e-18 时置 0。
   参与配对 = phantomPairs ∪ adjacentPairs（去重）。相邻对例：7.1 中层 L–R、R–Rss、
   Rss–Rsr、Rsr–Lsr、Lsr–Lss、Lss–L；上层 Tfl–Tfr、Tfr–Trr、Trr–Trl、Trl–Tfl。

八、声道映射（按声道总数兜底识别，12 路离散总线也能认出 7.1.4）
  标准顺序（VST3 / ITU / 离散总线，如 Reaper 的 12 路轨）
    7.1.4  12 路  L R C LFE Lss Rss Lsr Rsr Tfl Tfr Trl Trr
    7.1.2  10 路  L R C LFE Lss Rss Lsr Rsr Tsl Tsr
    5.1.4  10 路  L R C LFE Ls Rs Tfl Tfr Trl Trr
    7.1     8 路  L R C LFE Lss Rss Lsr Rsr
    5.1     6 路  L R C LFE Ls Rs
  具名布局（VST3 speaker arrangement / AU 的 AudioChannelSet）由 JUCE 封装按
  AudioChannelSet 枚举序重排，只有 7.1.4 与标准不同：
    L R C LFE Lss Rss Tfl Tfr Trl Trr Lsr Rsr（顶置排在 Lsr/Rsr 之前）
  Logic Pro 的 AU 总线（Apple Silicon）用 Logic 自己的 "B" 序（CoreAudio 的
  kAudioChannelLayoutTag_Logic_Atmos_7_1_4_B 等），再经 JUCE AU 封装重排后：
    7.1.4  12 路  L R Lsr Rsr Lss Rss Tfl Tfr Trl Trr C LFE
    7.1.2  10 路  L R Lsr Rsr Lss Rss C LFE Tsl Tsr
    5.1.4  10 路  L R Ls Rs C LFE Tfl Tfr Trl Trr
    7.1     8 路  L R Lss Rss Lsr Rsr C LFE
    5.1     6 路  L R Ls Rs C LFE
  Logic 的 10 声道 AU 总线是离散 10 路（7.1.2 与 5.1.4 同数），插件按 7.1.2 解析。
  Logic 分支只在 Apple Silicon 构建 + 宿主是 Logic Pro + 以 AU v2 加载时生效；
  Intel 切片、VST3、Standalone 走标准顺序。
  中层方位角：L -30°、C 0°、R +30°、Lss -110°、Rss +110°、Lsr -150°、Rsr +150°、
             Ls -110°、Rs +110°；LFE 只画环形标记，不参与方向计算。
  上层：Tfl -45°、Tfr +45°、Trl -135°、Trr +135°，7.1.2 的 Tsl -90°、Tsr +90°；
       仰角 45°（二维投影只取方位角）。
  方角房形态的画面角度是固定映射（L -45°、R +45°、Ls/Lsr -135°、Rs/Rsr +135°、
  Lss -90°、Rss +90°、Tsl -90°、Tsr +90°），与 DMI / PSI 用的真实方位角互不影响。

九、快捷键
  1 / 2 / 3   切换 方角房 / 极坐标 / 多边形
  Esc         关闭本说明书

十、已知限制
  1. 不是声压级：参考数字满刻度，没有校准麦克风链路，不是 dB SPL。
  2. 不加权：无 K 加权、无 BS.2051 权重，不能满足 BS.1770 合规报告。
  3. 不积分：只算当前块，不做 Leq / 短时 LUFS。
  4. 状态不持久化：形状 / 相关性 / 校准电平不写入工程，重开回默认。
  5. 相关性为零延迟宽带单值，不补偿声道间距离差，不细分频段。
  6. -60 dBFS 以下贴圆心，为画面稳定，不为测噪声底。
  7. 无 3D：本版只做二维投影；三维留给 Luminous，且不与二维同屏（切页）。
  8. 上层 DMI / PSI 已计算但未上界面。

十一、macOS / Pro Tools 格式
  Pro Tools 只加载 AAX，VST3 与 AU 都不会出现在插入槽里。
  要在 Mac + Pro Tools 上跑必须新增 AAX Native 构建：Avid 开发者账号 + AAX SDK +
  PACE 签名（iLok）+ Xcode 打 universal（arm64 + x86_64）+ Apple 公证。
  过渡办法：在 Pro Tools 里插入 AAX 包装宿主（Blue Cat Patchwork / DDMF Metaplugin），
  再在包装器内加载本插件的 VST3 / AU。
  移植关键点：Pro Tools 走 AAX 的多声道 stem 布局，不是 VST3 离散 12 路；
  需要按 AAX_eStemFormat 改写总线识别，其余是打包与签名工作。
  补充：VST3 / AU / Standalone 的 macOS 构建配置已完成（通用二元、11.0+、字体按平台切换），
  在 Mac 上用 ./scripts/build-macos.sh 一条命令出包，详见 docs/ISA_macOS_Build_Guide.md。
)TXT";

juce::String utf8 (const char* text) { return juce::String::fromUTF8 (text); }

// Small square "x" badge in the card's top-right corner.
class PanelCloseButton : public juce::Button
{
public:
    PanelCloseButton() : juce::Button ("close") { setSize (22, 22); }

    void paintButton (juce::Graphics& g, bool over, bool down) override
    {
        auto r = getLocalBounds().toFloat().reduced (0.5f);
        g.setColour (juce::Colour (0xFF1B2130).withAlpha (down ? 1.0f : 0.85f));
        g.fillRoundedRectangle (r, 3.0f);
        g.setColour (juce::Colour (0xFF3A4356));
        g.drawRoundedRectangle (r, 3.0f, 1.0f);

        g.setColour (over ? juce::Colour (0xFFE06C6C) : juce::Colour (0xFFBEC6D4));
        auto x = r.reduced (6.5f);
        g.drawLine (x.getX(), x.getY(), x.getRight(), x.getBottom(), 1.6f);
        g.drawLine (x.getRight(), x.getY(), x.getX(), x.getBottom(), 1.6f);
    }
};

} // namespace

HelpGlyphButton::HelpGlyphButton() : juce::Button ("help")
{
    setSize (16, 16);
    setTooltip (utf8 ("打开说明书"));
}

void HelpGlyphButton::paintButton (juce::Graphics& g, bool over, bool down)
{
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    const juce::Colour ring = over ? juce::Colour (0xFF2ED3C6) : juce::Colour (0xFF5B6478);

    g.setColour (juce::Colour (0xFF0B0E15));
    g.fillEllipse (r);
    g.setColour (ring.withAlpha (down ? 1.0f : 0.85f));
    g.drawEllipse (r, 1.0f);

    g.setColour (over ? juce::Colour (0xFF2ED3C6) : juce::Colour (0xFFBEC6D4));
    g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
    g.drawText ("?", getLocalBounds(), juce::Justification::centred, false);
}

HelpPanel::HelpPanel()
{
    m_body.setMultiLine (true, true);
    m_body.setReadOnly (true);
    m_body.setScrollbarsShown (true);
    m_body.setPopupMenuEnabled (false);
    m_body.setCaretVisible (false);
    m_body.setFont (uiSans (13.0f));
    m_body.setColour (juce::TextEditor::backgroundColourId, juce::Colour (0xFF070A10));
    m_body.setColour (juce::TextEditor::textColourId, juce::Colour (0xFFC6CEDA));
    m_body.setColour (juce::TextEditor::outlineColourId, juce::Colours::transparentBlack);
    m_body.setColour (juce::TextEditor::focusedOutlineColourId, juce::Colours::transparentBlack);
    m_body.setColour (juce::TextEditor::highlightColourId, juce::Colour (0xFF2ED3C6).withAlpha (0.22f));
    m_body.setColour (juce::ScrollBar::thumbColourId, juce::Colour (0xFF3A4356));
    m_body.setColour (juce::ScrollBar::backgroundColourId, juce::Colour (0xFF101320));
    m_body.setText (utf8 (kHelpText), false);
    addAndMakeVisible (m_body);

    auto close = std::make_unique<PanelCloseButton>();
    close->onClick = [this] { if (onClose) onClose(); };
    m_close = std::move (close);
    addAndMakeVisible (*m_close);

    setWantsKeyboardFocus (true);
}

void HelpPanel::paint (juce::Graphics& g)
{
    // Dim the editor behind so the card reads as a separate sheet of paper.
    g.fillAll (juce::Colour (0xE607080D));
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillRoundedRectangle (m_card.toFloat().translated (0.0f, 2.0f), 8.0f);

    g.setColour (juce::Colour (0xFF11151F));
    g.fillRoundedRectangle (m_card.toFloat(), 8.0f);
    g.setColour (juce::Colour (0xFF3A4356));
    g.drawRoundedRectangle (m_card.toFloat(), 8.0f, 1.0f);

    // Title bar: ISA mark, rule, then the manual label.
    auto header = m_card.withHeight (40).reduced (16, 0);
    g.setColour (juce::Colour (0xFF2ED3C6));
    g.fillRect (header.getX(), header.getBottom() - 9, 18, 2);
    g.setColour (juce::Colour (0xFFBEC6D4));
    g.setFont (juce::FontOptions (15.0f, juce::Font::bold));
    g.drawText (utf8 ("ISA 说明书"), header.withTrimmedBottom (10), juce::Justification::centredLeft, false);

    g.setColour (juce::Colour (0xFF6B7688));
    g.setFont (juce::FontOptions (11.5f));
    g.drawText (utf8 ("Immersive Surround Analyser · v0.9"),
                header.withTrimmedBottom (10), juce::Justification::centredRight, false);
}

void HelpPanel::resized()
{
    const int cardW = juce::jmin (getWidth() - 56, 760);
    const int cardH = juce::jmin (getHeight() - 64, 640);
    m_card = juce::Rectangle<int> (cardW, cardH).withCentre (getLocalBounds().getCentre());

    auto inner = m_card.reduced (16, 12);
    inner.removeFromTop (34);
    m_body.setBounds (inner);
    if (m_close != nullptr)
        m_close->setBounds (m_card.getRight() - 16 - 22, m_card.getY() + 12, 22, 22);
}

void HelpPanel::mouseDown (const juce::MouseEvent& e)
{
    if (! m_card.contains (e.getPosition()) && onClose)
        onClose();
}

bool HelpPanel::keyPressed (const juce::KeyPress& key)
{
    if (key == juce::KeyPress::escapeKey)
    {
        if (onClose) onClose();
        return true;
    }
    return false;
}

void HelpPanel::visibilityChanged()
{
    if (isVisible())
    {
        grabFocus();
        m_body.moveCaretToTop (false);
    }
}

void HelpPanel::grabFocus()
{
    grabKeyboardFocus();
}

} // namespace ssa
