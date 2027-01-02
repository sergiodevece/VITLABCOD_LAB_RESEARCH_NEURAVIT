#include "Editor.h"
#include "Processor.h"
#include "Presets.h"
#include <array>
#include <cmath>
#include <map>

namespace
{
using namespace juce;
using Rect = Rectangle<float>;
using PointF = Point<float>;
using State = AudioProcessorValueTreeState;
constexpr int width = 1080, height = 780;
constexpr float pi = MathConstants<float>::pi;
constexpr int sol[] = {174,285,396,417,528,639,741,852,963};
const Colour ink (0xff345772), dark (0xff173e58), blue (0xff126e99), ice (0xff209fd0),
             border (0xffc4dbe9), snow (0xfff9fdff);

String txt (const char* utf8) { return String::fromUTF8 (utf8); }
String fmt (double x, int n = 0) { return String (x, n).replaceCharacter ('.', ','); }
String noteName (int note)
{
    if (note >= 128) return "PAD";
    static const char* names[] = {"Do","Do#","Re","Re#","Mi","Fa","Fa#","Sol","Sol#","La","La#","Si"};
    return String (names[note % 12]) + String (note / 12 - 1);
}
String freq (double x) { return x >= 1000 ? fmt (x/1000., 1) + " kHz" : fmt (x) + " Hz"; }

Font uiFont (float size, int style)
{
   #if JUCE_MAJOR_VERSION >= 8
    return Font (FontOptions (size, style));
   #else
    return Font (size, style);
   #endif
}
void label (Graphics& g, Rect r, const String& s, float size, Colour c = ink,
            int alignment = Justification::centred, bool bold = false, bool mono = false)
{
    auto f = uiFont (size, bold ? Font::bold : Font::plain);
    if (mono)
    {
        f.setTypefaceName (Font::getDefaultMonospacedFontName());
        f.setHeight (size * 1.10f);
    }
    g.setFont (f);
    g.setColour (c);
    g.drawFittedText (s, r.toNearestInt(), Justification (alignment), 1, .53f);
}
void gradient (Graphics& g, Rect r, Colour top, Colour bottom, float rounding)
{
    g.setGradientFill (ColourGradient (top, r.getTopLeft(), bottom, r.getBottomLeft(), false));
    g.fillRoundedRectangle (r, rounding);
}

// VITLABCOD Audio Pro and NEURAVIT. Original stencil paths, coordinate
// systems and transformations from NEURAVIT Polar UI 01.7. The black
// cut-outs in the SVG mask use the even-odd rule on the bat silhouette.
struct Insignia
{
    Path body, trim, model;
    Insignia()
    {
        body.setUsingNonZeroWinding (false);
        trim.setUsingNonZeroWinding (false);
        trim.addPath (Drawable::parseSVGPath ("M26 16L71 16L71 19L74 19L74 22L69 22L69 19L26 19Z"), AffineTransform::scale (1.0f, 1.0f).translated (0.0f, 0.0f));
        trim.addPath (Drawable::parseSVGPath ("M19 22h4v1h-4ZM19 37h4v1h-4ZM17 23h5v1h-5ZM17 36h5v1h-5ZM15 24h5v1h-5ZM15 35h5v1h-5ZM13 25h5v1h-5ZM13 34h5v1h-5ZM12 26h5v1h-5ZM12 33h5v1h-5ZM11 27h5v1h-5ZM11 32h5v1h-5ZM10 28h5v1h-5ZM10 31h5v1h-5ZM9 29h5v1h-5ZM9 30h5v1h-5Z"), AffineTransform::scale (1.0f, 1.0f).translated (0.0f, 0.0f));
        trim.addPath (Drawable::parseSVGPath ("M26 16L71 16L71 19L74 19L74 22L69 22L69 19L26 19Z"), AffineTransform::scale (-1.0f, 1.0f).translated (180.0f, 0.0f));
        trim.addPath (Drawable::parseSVGPath ("M19 22h4v1h-4ZM19 37h4v1h-4ZM17 23h5v1h-5ZM17 36h5v1h-5ZM15 24h5v1h-5ZM15 35h5v1h-5ZM13 25h5v1h-5ZM13 34h5v1h-5ZM12 26h5v1h-5ZM12 33h5v1h-5ZM11 27h5v1h-5ZM11 32h5v1h-5ZM10 28h5v1h-5ZM10 31h5v1h-5ZM9 29h5v1h-5ZM9 30h5v1h-5Z"), AffineTransform::scale (-1.0f, 1.0f).translated (180.0f, 0.0f));
        body.addPath (Drawable::parseSVGPath ("M70 20H80V5H82V7H84V9H86V11H88V13H92V11H94V9H96V7H98V5H100V20H110V38H108V40H98V42H95V45H92V48H91V50H89V48H88V45H85V42H82V40H72V38H70Z"), AffineTransform::scale (1.0f, 1.0f).translated (0.0f, 0.0f));
        body.addPath (Drawable::parseSVGPath ("M84 16h4v4h-4ZM92 16h4v4h-4Z"), AffineTransform::scale (1.0f, 1.0f).translated (0.0f, 0.0f));
        trim.addPath (Drawable::parseSVGPath ("M0 0H4V7H5V9H6V10H7V9H8V7H9V0H13V8H12V10H11V12H9V14H4V12H2V10H1V8H0Z"), AffineTransform::scale (1.0f, 1.0f).translated (27.0f, 23.0f));
        trim.addPath (Drawable::parseSVGPath ("M0 0h9v3h-9ZM3 3h3v8h-3ZM0 11h9v3h-9Z"), AffineTransform::scale (1.0f, 1.0f).translated (43.0f, 23.0f));
        trim.addPath (Drawable::parseSVGPath ("M0 0h12v3h-12ZM4 3h4v11h-4Z"), AffineTransform::scale (1.0f, 1.0f).translated (55.0f, 23.0f));
        body.addPath (Drawable::parseSVGPath ("M0 0h4v11h-4ZM0 11h10v3h-10Z"), AffineTransform::scale (1.0f, 1.0f).translated (73.0f, 23.0f));
        body.addPath (Drawable::parseSVGPath ("M0 14V2H2V0H8V2H10V14H7V10H3V14ZM3 3V7H7V3Z"), AffineTransform::scale (1.0f, 1.0f).translated (85.0f, 23.0f));
        body.addPath (Drawable::parseSVGPath ("M0 0H8V1H10V6H8V8H10V13H8V14H0ZM3 3V6H7V3ZM3 8V11H7V8Z"), AffineTransform::scale (1.0f, 1.0f).translated (97.0f, 23.0f));
        trim.addPath (Drawable::parseSVGPath ("M2 0H9V2H11V5H7V3H4V11H7V9H11V12H9V14H2V12H0V2H2Z"), AffineTransform::scale (1.0f, 1.0f).translated (113.0f, 23.0f));
        trim.addPath (Drawable::parseSVGPath ("M2 0H9V2H11V12H9V14H2V12H0V2H2ZM4 3V11H7V3Z"), AffineTransform::scale (1.0f, 1.0f).translated (127.5f, 23.0f));
        trim.addPath (Drawable::parseSVGPath ("M0 0H8V2H10V3H11V11H10V12H8V14H0ZM4 3V11H6V10H8V4H6V3Z"), AffineTransform::scale (1.0f, 1.0f).translated (142.0f, 23.0f));
        trim.addPath (Drawable::parseSVGPath ("M0 14V2H2V0H8V2H10V14H7V10H3V14ZM3 3V7H7V3Z"), AffineTransform::scale (0.5f, 0.5f).translated (49.0f, 54.5f));
        trim.addPath (Drawable::parseSVGPath ("M0 0H3V11H8V0H11V12H9V14H2V12H0Z"), AffineTransform::scale (0.5f, 0.5f).translated (59.0f, 54.5f));
        trim.addPath (Drawable::parseSVGPath ("M0 0H8V2H10V3H11V11H10V12H8V14H0ZM4 3V11H6V10H8V4H6V3Z"), AffineTransform::scale (0.5f, 0.5f).translated (69.5f, 54.5f));
        trim.addPath (Drawable::parseSVGPath ("M0 0h9v3h-9ZM3 3h3v8h-3ZM0 11h9v3h-9Z"), AffineTransform::scale (0.5f, 0.5f).translated (80.0f, 54.5f));
        trim.addPath (Drawable::parseSVGPath ("M2 0H9V2H11V12H9V14H2V12H0V2H2ZM4 3V11H7V3Z"), AffineTransform::scale (0.5f, 0.5f).translated (89.5f, 54.5f));
        trim.addPath (Drawable::parseSVGPath ("M0 0H9V2H11V8H9V10H4V14H0ZM4 3V7H8V3Z"), AffineTransform::scale (0.5f, 0.5f).translated (104.5f, 54.5f));
        trim.addPath (Drawable::parseSVGPath ("M0 0H9V2H11V8H9V10H8V11H10V13H11V14H7V12H6V10H4V14H0ZM4 3V7H8V3Z"), AffineTransform::scale (0.5f, 0.5f).translated (115.0f, 54.5f));
        trim.addPath (Drawable::parseSVGPath ("M2 0H9V2H11V12H9V14H2V12H0V2H2ZM4 3V11H7V3Z"), AffineTransform::scale (0.5f, 0.5f).translated (125.5f, 54.5f));
        model = Drawable::parseSVGPath ("M2 28V2.5L30 27.5V2M49 2H77M49 14.7H72M49 28H77M96 2V18Q96 28 106 28H115Q125 28 125 18V2M144 28V2H164C175 2 175 16 164 16H152M161 16L173 28M190 28L206 2L222 28M231 2L247 28L263 2M280 2V28M298 2H329M313.5 2V28");
    }
    void draw (Graphics& g) const
    {
        g.setColour (ink);
        const auto place = AffineTransform::scale (.75f).translated (30, 15);
        g.fillPath (trim, place);
        g.fillPath (body, place);
        g.strokePath (model, PathStrokeType (2.55f * .78f, PathStrokeType::curved,
                                             PathStrokeType::square),
                      AffineTransform::scale (.78f).translated (411, 28));
    }
};

struct ButtonFace final : TextButton
{
    bool audition = false;
    void paintButton (Graphics& g, bool hover, bool down) override
    {
        auto r = getLocalBounds().toFloat().reduced (1.5f, 2.5f);
        const bool active = getToggleState() || down;
        const auto radius = r.getHeight() * .5f;
        g.setColour (dark.withAlpha (isEnabled() ? .07f : .03f));
        g.fillRoundedRectangle (r.translated (0, 2), radius);
        gradient (g, r, active ? Colour (0xff35799d) : Colours::white,
                  active ? Colour (0xff1e587a) : (hover || audition) ? Colour (0xffccefff) : Colour (0xffedf5f9), radius);
        g.setColour (hover && isEnabled() ? ice : border);
        g.drawRoundedRectangle (r, radius, 1);
        label (g, r.reduced (4, 0), getButtonText(), 13.8f,
               !isEnabled() ? Colour (0xff92aebf) : active ? Colours::white : audition ? blue : dark,
               Justification::centred, true);
    }
};
struct MenuSkin final : LookAndFeel_V4
{
    MenuSkin() : LookAndFeel_V4 (getLightColourScheme())
    {
        setColour (ComboBox::textColourId, dark);
        setColour (PopupMenu::backgroundColourId, snow);
        setColour (PopupMenu::textColourId, ink);
        setColour (PopupMenu::highlightedBackgroundColourId, Colour (0xffd5efff));
        setColour (PopupMenu::highlightedTextColourId, dark);
    }
    Font getComboBoxFont (ComboBox&) override { return uiFont (16.0f, Font::bold); }
    void positionComboBoxText (ComboBox& b, Label& l) override
    {
        l.setBounds (0, 0, b.getWidth() - 17, b.getHeight());
        l.setFont (getComboBoxFont (b));
    }
    void drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox& box) override
    {
        const auto x = (float) w - 10, y = (float) h/2;
        g.setColour (box.isMouseOverOrDragging (true) ? ice : blue);
        g.drawLine (x-4, y-2, x, y+2, 1.5f);
        g.drawLine (x, y+2, x+4, y-2, 1.5f);
    }
};

struct Parameter final : Slider
{
    enum Type { brightness, twin, attack, release, rate, depth, space, volume, pan, cutoff, level, tuning };
    Type type = brightness;
    std::unique_ptr<State::SliderAttachment> attachment;
    void connect (Type t, const char* tag, const char* name, State& s)
    {
        type = t;
        setName (txt (name));
        setTitle (getName());
        setTextBoxStyle (NoTextBox, false, 0, 0);
        setSliderStyle (type >= cutoff ? LinearHorizontal : RotaryHorizontalVerticalDrag);
        setMouseDragSensitivity (165);
        attachment = std::make_unique<State::SliderAttachment> (s, tag, *this);
    }
    String reading() const
    {
        const auto v = getValue();
        switch (type)
        {
            case brightness: case cutoff: return freq (v);
            case attack: case release: return v < 1 ? fmt (v * 1000) + " ms" : fmt (v, 2) + " s";
            case twin: return fmt (v, 1) + " ct";
            case rate: return fmt (v, 2) + " Hz";
            case pan: return "1/" + String (1 << jlimit (0,5,roundToInt (v)));
            case tuning: return fmt (v, std::abs (v - std::round (v)) > .0001 ? 3 : 0) + " Hz";
            default: return fmt (v) + " %";
        }
    }
    void mouseDrag (const MouseEvent& e) override
    {
        if (type < cutoff) setMouseDragSensitivity (e.mods.isShiftDown() ? 940 : 165);
        Slider::mouseDrag (e);
    }
    void paint (Graphics& g) override
    {
        const auto v = (float) valueToProportionOfLength (getValue());
        auto r = getLocalBounds().toFloat();
        const auto w = r.getWidth();
        if (type >= cutoff)
        {
            label (g, {8, 0, w*.42f, 18}, getName(), 12, ink, Justification::centredLeft, false, true);
            label (g, {w*.41f, 0, w*.59f-8, 18}, reading(), 12, blue, Justification::centredRight, false, true);
            const auto x = 9 + (w-18)*v;
            g.setColour (border);
            g.fillRoundedRectangle (9, 29, w-18, 3, 1.5f);
            g.setColour (ice);
            g.fillRoundedRectangle (9, 29, x-9, 3, 1.5f);
            g.setColour (dark.withAlpha (.11f));
            g.fillEllipse (x-8, 25, 16, 16);
            g.setColour (snow);
            g.fillEllipse (x-8, 22.5f, 16, 16);
            g.setColour (Colour (0xff72b6d6));
            g.drawEllipse (x-8, 22.5f, 16, 16, .95f);
            return;
        }

        const bool small = type == pan;
        PointF centre (w/2, small ? 28.f : 57.f);
        float radius = small ? 20.f : 38.f;
        const float span = pi * .80f, theta = (2*v-1) * span;
        auto at = [&] (float mult, float a) { return centre.getPointOnCircumference (mult*radius, a); };
        const int steps = small ? 5 : 24;
        g.setColour (Colour (0xff82a7c3));
        for (int i=0; i<=steps; ++i)
        {
            const auto a = span * (2.f*(float)i/(float)steps-1);
            g.drawLine ({at (1.22f, a), at (1.29f, a)}, 1);
        }
        auto arc = [&] (float end, Colour c)
        {
            Path path;
            path.addCentredArc (centre.x, centre.y, radius*1.14f, radius*1.14f, 0, -span, end, true);
            g.setColour (c);
            g.strokePath (path, PathStrokeType (1.75f));
        };
        arc (span, border);
        arc (theta, isMouseOverOrDragging() ? Colour (0xff06bbef) : ice);
        r = Rect (radius*2, radius*2).withCentre (centre);
        for (int i=7;i>0;--i)
        {
            g.setColour (Colour (0xff20567a).withAlpha (.036f));
            g.fillEllipse (r.expanded ((float)i).translated (0,radius*.21f));
        }
        g.setGradientFill (ColourGradient (snow, r.getTopLeft(), Colour (0xff6ba5bf), r.getBottomLeft(), false));
        g.fillEllipse (r.expanded (1).translated (0, radius*.13f));
        g.setColour (Colours::white);
        g.drawEllipse (r.translated (0, radius*.12f), 1.5f);
        g.setGradientFill (ColourGradient (Colours::white, r.getTopLeft(), Colour (0xffe6f3fb), r.getBottomRight(), false));
        g.fillEllipse (r);
        g.setColour (border);
        g.drawEllipse (r, 1);
        g.setColour (Colours::white);
        g.drawEllipse (r.reduced (2), 2);
        Path marker;
        marker.startNewSubPath (at (.44f, theta));
        marker.lineTo (at (.85f, theta));
        g.setColour (Colour (0xff178eb5));
        g.strokePath (marker, PathStrokeType (small ? 2.f : 2.9f, PathStrokeType::curved, PathStrokeType::rounded));
        if (!small)
        {
            label (g, {0, 111, w, 20}, getName(), 15.f, ink, Justification::centred, true);
            label (g, {0, 131, w, 18}, reading(), 13.1f, blue, Justification::centred, false, true);
        }
    }
};

// Stationary contours from Polar. Repaint only after a pitch or timbre change.
struct Wave final : Component
{
    std::array<float, 7> input {};
    Wave() { setBufferedToImage (true); setInterceptsMouseClicks (false, false); }
    void update (const std::array<float,7>& values)
    {
        if (input != values) { input = values; repaint(); }
    }
    void paint (Graphics& g) override
    {
        const auto [hz, active, shape, bright, rate, depth, space] = input;
        const float p = jlimit (-1.7f, 1.7f, std::log2 (jmax (hz, 1.f)/432.f)*.78f) + active*.27f;
        const float amp = (1.f + active*.06f) * (.93f + space*.0022f);
        const float mod = rate > 0 ? depth*.01f : 0, tilt = (bright/16000-.25f)*.21f;
        const float w = (float)getWidth(), h = (float)getHeight();
        auto contour = [&] (int i, float t, float u)
        {
            const float x = t - .5f;
            const float env = std::exp (-x*x*(19+2*i));
            const float a = 2*pi*x*(1.68f+shape*.15f+jmin (.4f,mod))+.15f*p;
            const float y = i==0 ? .331f*std::sin (a+.19f+1.6f*u+p*.46f)+.079f*std::sin (2*a+u*1.9f-.6f*shape)
                          : i==1 ? -.345f*std::sin (a*1.12f-.06f-u*1.53f-p*.52f)+.052f*std::cos (2.4f*a-u-.44f*shape)
                                 : .199f*std::sin (a*1.31f+1.85f+1.35f*u-p*.4f)+.034f*std::cos (a*2+u*.44f);
            return env*amp*(y*(.95f+.12f*u+tilt)+u*.035f + mod*.091f*std::sin (2*pi*x*(5+rate*.12f)+p+2*u));
        };
        float hi = -1, lo = 1;
        for (int i=0;i<3;++i)
            for (int k=0;k<=8;++k)
                for (int j=0;j<=60;++j)
                {
                    float y=contour (i,j/60.f,k/4.f-1);
                    hi=jmax (hi,y); lo=jmin (lo,y);
                }
        const float vertical=jmin (1.f, (active>0 ? .79f : .73f)/jmax (.001f, hi-lo));
        constexpr uint32 hues[3][4] = { {0xff49cde4,0xff438acf,0xff5597dd,0xff54e2f0},
                                         {0xff6bd7e8,0xff5eb4ed,0xff347fd1,0xff22c6dc},
                                         {0xff69aad8,0xff4bcde7,0xff79a9ec,0xff57d6e0} };
        constexpr int count = 23;
        for (int i : {2,0,1})
            for (int k=0;k<=count+1;++k)
            {
                const bool highlight = k>count;
                const float u=highlight ? -.63f : k*2.f/count-1;
                ColourGradient glow (Colours::transparentWhite, w*.07f, 0,
                                     Colours::transparentWhite, w*.93f, 0, false);
                const float alpha = (i==2?.21f:.35f)+.14f*u*u*u*u;
                for (int c=0;c<4;++c)
                    glow.addColour ((c+1)*.2, highlight ? Colours::white.withAlpha (.9f)
                                                         : Colour (hues[i][c]).withAlpha (alpha));
                Path path;
                for (int j=0;j<=256;++j)
                {
                    const auto t=j/256.f;
                    const float y = h*(.5f+vertical*((hi+lo)*.5f-contour (i,t,u)));
                    if (j==0) path.startNewSubPath (0,y); else path.lineTo (t*w,y);
                }
                g.setGradientFill (glow);
                g.strokePath (path, PathStrokeType (highlight ? 1.3f : (k==0 || k==count) ? 1.f : .66f));
            }
    }
};

struct Keyboard final : Component
{
    explicit Keyboard (NeuravitProcessor& processor) : proc (processor)
    {
        setTitle ("Teclado");
        setMouseCursor (MouseCursor::PointingHandCursor);
    }
    ~Keyboard() override { releaseAll(); }
    NeuravitProcessor& proc;
    std::map<int,int> fingers;
    std::array<bool,137> down {};
    int first=48, reference=57;
    bool pads=false;
    void refresh()
    {
        bool changed=false;
        for (int n=0;n<137;++n)
            if (const bool on=proc.held (n); down[(size_t)n]!=on)
            {
                down[(size_t)n]=on;
                changed=true;
            }
        if (changed) repaint();
    }
    void releaseAll()
    {
        for (const auto& pair : fingers) proc.keyOff (pair.second);
        fingers.clear();
    }
    static bool isBlack (int n)
    {
        return (0x54a & (1 << (n%12))) != 0;
    }
    Rect key (int i) const
    {
        const auto w = getWidth()/15.f;
        const float y=pads?42.f:1.f, h=getHeight()-y-3;
        static const int before[] = {0,1,1,2,2,3,4,4,5,5,6,6};
        const auto col=(float)(i/12*7+before[i%12]);
        return isBlack (i) ? Rect ((col-.31f)*w, y, w*.62f, h*.62f)
                           : Rect (col*w+.5f, y, w-1, h);
    }
    Rect pad (int i) const
    {
        const auto w=getWidth()/9.f;
        return {i*w+1.5f,1,w-3,32};
    }
    int hit (PointF pos) const
    {
        if (pads)
            for (int i=0;i<9;++i) if (pad(i).contains (pos)) return 128+i;
        for (bool black : {true,false})
            for (int i=0;i<=24;++i)
                if (isBlack(i)==black && key(i).contains (pos)) return first+i;
        return -1;
    }
    void touch (int id, int note)
    {
        auto it=fingers.find (id);
        if (it!=fingers.end())
        {
            if (note==it->second) return;
            proc.keyOff (it->second);
            fingers.erase (it);
        }
        if (note>=0) { fingers[id]=note; proc.keyOn (note); }
    }
    void mouseDown (const MouseEvent& e) override { touch (e.source.getIndex(),hit(e.position)); }
    void mouseDrag (const MouseEvent& e) override { touch (e.source.getIndex(),hit(e.position)); }
    void mouseUp   (const MouseEvent& e) override { touch (e.source.getIndex(),-1); }
    void paint (Graphics& g) override
    {
        if (pads)
            for (int i=0;i<9;++i)
            {
                auto p=pad(i);
                g.setColour (down[128+i] ? blue : Colour (0xffe6f4fd));
                g.fillRoundedRectangle (p,8);
                label (g,p,String(sol[i])+" Hz",14,down[128+i]?snow:ink);
            }
        auto bed=getLocalBounds().toFloat();
        bed.removeFromTop (pads?42.f:1.f);
        g.setColour (Colour (0xff84a9be));
        g.fillRoundedRectangle (bed,5);
        for (bool black : {false,true})
            for (int i=0;i<=24;++i)
            {
                if (isBlack(i)!=black) continue;
                auto r=key(i);
                const int m=first+i;
                const bool on=down[(size_t)m];
                if (black)
                {
                    g.setColour (dark.withAlpha (.13f));
                    g.fillRoundedRectangle (r.expanded (3).translated (0,4),7);
                    g.setColour (blue.withAlpha (.68f));
                    g.fillRoundedRectangle (r.translated (0,3),5);
                }
                gradient (g,r,on?Colour (0xff78d3f0):black?Colour (0xffa4cce1):Colour (0xfff0f6fa),
                            on?Colour (0xff29abd7):black?Colour (0xffc7e7f8):Colours::white,5);
                g.setColour (snow.withAlpha (.87f));
                g.drawRoundedRectangle (r.reduced (black?3.f:1.f),4,1);
                if (!black && (m%12==0 || (!pads && m==reference)))
                    label (g,r.removeFromBottom (31),noteName(m),12,ink,Justification::centred,false,true);
                if (!pads && m==reference)
                {
                    g.setColour (blue);
                    g.fillEllipse (r.getCentreX()-2.5f, r.getBottom()-5,5,5);
                }
            }
        gradient (g,bed.removeFromTop (22),Colour (0x57234962),Colour (0x00234962),4);
    }
};
}

class NeuravitEditor::Panel final : public juce::Component, private juce::Timer
{
public:
    explicit Panel (NeuravitProcessor& processor)
        : proc (processor), keyboard (processor)
    {
        setSize (width,height);
        setLookAndFeel (&skin);
        setOpaque (true);
        addAndMakeVisible (wave);
        wave.setBounds (270, 79, 540, 184);

        // A transparent native button keeps preset navigation accessible.
        addAndMakeVisible (preset);
        preset.setBounds (61, 138, 265, 59);
        preset.setAlpha (0.0f);
        preset.setMouseCursor (MouseCursor::PointingHandCursor);
        preset.onClick = [this] { openPresets(); };
        makeButton (previous, "<", 64,203,39,"Preset anterior");
        makeButton (next, ">", 104,203,39,"Preset siguiente");
        previous.onClick = [this] { choose ((current+13)%14); };
        next.onClick = [this] { choose ((current+1)%14); };

        const char* ids[] = {"bright","detune","attack","release","rate","depth","space","volume",
                             "pan","cutoff","level","tuning"};
        const char* labels[] = {"Brillo","Doble","Ataque","Release","Velocidad AM","Profundidad",
                                "Espacio","Volumen","Pan","Filtro","Nivel","La4"};
        for (size_t i=0;i<knobs.size();++i)
        {
            auto& control=knobs[i];
            addAndMakeVisible (control);
            control.connect (static_cast<Parameter::Type>(i),ids[i],labels[i],proc.state);
            if (i<8) control.setBounds (31+juce::roundToInt (i*127.5), 287, 125, 152);
        }
        knobs[Parameter::pan].setBounds (648, 514, 59, 57);
        knobs[Parameter::cutoff].setBounds (729, 521, 163, 45);
        knobs[Parameter::level].setBounds (901, 521, 142, 45);
        knobs[Parameter::tuning].setBounds (889, 19, 157, 44);

        for (auto* menu : { &waveform, &motion })
        {
            addAndMakeVisible (menu);
            menu->setMouseCursor (MouseCursor::PointingHandCursor);
        }
        waveform.setBounds (52, 460, 103, 37);
        waveform.setTitle ("Forma de onda");
        waveform.addItemList ({"Seno", txt ("Ámbar"), "Cristal", "Cuerda", txt ("Órgano")}, 1);
        motion.setBounds (463, 533, 102, 34);
        motion.setTitle ("Movimiento");
        motion.addItemList ({"Lento","Natural","Vivo"},1);
        waveAttach = std::make_unique<State::ComboBoxAttachment> (proc.state, "wave", waveform);
        paceAttach = std::make_unique<State::ComboBoxAttachment> (proc.state, "pace", motion);

        makeButton (restore, "Reset", 166,459,63,"Restaurar sonido del preset");
        makeButton (preview, "Escuchar", 322,459,105,"Escuchar la nota de referencia");
        makeButton (hold, "Hold", 434,459,77,"Hold");
        makeButton (bloom, "BLOOM", 518,459,115,"Activar o detener BLOOM");
        makeButton (panic, "PANIC", 640,459,89,"Apagar el sonido");
        makeButton (minus, "-", 905,459,37,"Bajar octava");
        makeButton (plus, "+", 1009,459,37,"Subir octava");
        makeButton (replace, "Sustituir", 284,525,89,"Sustituir las capas en la siguiente captura");
        makeButton (undo, "Deshacer", 377,525,78,txt ("Quitar la última capa"));
        hold.setClickingTogglesState (true);
        bloom.setClickingTogglesState (true);
        holdAttach = std::make_unique<State::ButtonAttachment> (proc.state, "hold", hold);
        bloomAttach = std::make_unique<State::ButtonAttachment> (proc.state, "bloom", bloom);
        preview.audition=true;
        preview.onClick = [this]
        {
            if (listening>=0) { stopPreview(); return; }
            if (bloom.getToggleState() || hold.getToggleState()) return;
            listening = keyboard.pads ? 132 : nv::presets[current].note;
            proc.keyOn (listening);
            preview.setButtonText ("Detener");
            until = juce::Time::getMillisecondCounterHiRes()
                        + juce::jmax (2400.,knobs[Parameter::attack].getValue()*1000.+1200.);
        };
        hold.onClick = bloom.onClick = [this] { stopPreview(); };
        panic.onClick = [this] { stopPreview(); keyboard.releaseAll(); proc.panic(); };
        minus.onClick = [this] { shift (-1); };
        plus.onClick = [this] { shift (1); };
        restore.onClick = [this] { choose (current); };
        undo.onClick = [this] { proc.undo(); };
        replace.onClick = [this] { proc.replaceNext(); };
        addAndMakeVisible (keyboard);
        keyboard.setBounds (30,587,1020,164);
        timerCallback();
        startTimerHz (24);
    }

    ~Panel() override
    {
        stopTimer();
        stopPreview();
        keyboard.releaseAll();
        setLookAndFeel (nullptr);
    }

    void paint (juce::Graphics& g) override
    {
        auto body=getLocalBounds().toFloat();
        g.setGradientFill (juce::ColourGradient (juce::Colours::white, body.getTopLeft(),
                                               juce::Colour (0xffe6f0f8),body.getBottomRight(),false));
        g.fillAll();
        g.setColour (juce::Colours::white.withAlpha (.4f));
        g.fillRoundedRectangle (body.reduced (1),16);
        g.setColour (border);
        g.drawRoundedRectangle (body.reduced (1),16,1);
        brand.draw (g);

        // LCD.
        Rect lcd (30,78,1020,186);
        juce::ColourGradient field (juce::Colour(0xffd9ecf8),lcd.getTopLeft(),
                                    juce::Colour(0xffc2e9fc),lcd.getBottomLeft(),false);
        field.addColour (.44,juce::Colour(0xfff9fdff));
        g.setGradientFill (field);
        g.fillRoundedRectangle (lcd,16);
        g.setColour (juce::Colour (0xffbad5e6));
        g.drawRoundedRectangle (lcd,16,1);
        g.setColour (juce::Colour (0xffb7d4e4));
        g.drawHorizontalLine (79,48,1032);
        g.setColour (juce::Colours::white);
        g.drawHorizontalLine (263,43,1037);
        const auto& patch=nv::presets[current];
        const juce::String counter = juce::String (current+1).paddedLeft ('0',2) + " / 14  |  ";
        label (g,{68,113,282,23}, counter + txt (patch.kind).toUpperCase(),13.2f,
               ink,juce::Justification::centredLeft,false,true);
        const auto name=txt (patch.name).upToFirstOccurrenceOf (txt (" · "), false, false);
        label (g,{64,135,237,61},current<4 ? name : txt (patch.name),46.f,
               preset.isMouseOver() ? blue : dark,juce::Justification::centredLeft);
        g.setColour (blue);
        g.drawLine (306,164,311,169,1.3f);
        g.drawLine (311,169,316,164,1.3f);
        if (keyboard.pads)
            label (g,{159,208,110,24},"9 PADS",12,ink,juce::Justification::centredLeft,false,true);
        const bool active = sounding>=0;
        int n = active ? sounding : keyboard.pads ? 132 : patch.note;
        auto top = (active ? txt ("NOTA · ") : txt ("REFERENCIA · ")) + noteName (n).toUpperCase();
        label (g,{746,113,267,23},top,13.2f,ink,juce::Justification::centredRight,false,true);
        const double f=frequency(n);
        label (g,{747,134,231,62},fmt(f,std::abs(f-528)>.002 && std::abs(f-528)<.01 ? 3 : 2),
               48,dark,juce::Justification::centredRight);
        label (g,{985,152,34,41},"Hz",24,ink,juce::Justification::centredLeft);
        const auto am = knobs[4].getValue()>0 && knobs[5].getValue()>0 ?
                           "AM  " + knobs[4].reading() : juce::String ("AM OFF");
        label (g,{790,206,223,25},am,13.2f,ink,juce::Justification::centredRight,false,true);
        g.setColour (border);
        g.drawHorizontalLine (448,30,1050);
        g.drawVerticalLine (540,307,420);
        g.setColour (blue);
        juce::Path sine;
        sine.startNewSubPath (31,479);
        sine.cubicTo (35,479,35,469,40,479);
        sine.cubicTo (45,489,45,479,49,479);
        g.strokePath (sine, juce::PathStrokeType (1.45f));
        const int offset=(keyboard.first - base)/12;
        label (g,{943,460,65,37},juce::String ("Oct. ")+(offset>0?"+":"")+juce::String (offset),
               12.5f,ink,juce::Justification::centred,false,true);
        drawBloom (g);
    }

private:
    NeuravitProcessor& proc;
    MenuSkin skin;
    Insignia brand;
    Wave wave;
    Keyboard keyboard;
    std::array<Parameter,12> knobs;
    ButtonFace previous,next,restore,preview,hold,bloom,panic,minus,plus,replace,undo;
    juce::TextButton preset;
    juce::ComboBox waveform,motion;
    std::unique_ptr<State::ComboBoxAttachment> waveAttach,paceAttach;
    std::unique_ptr<State::ButtonAttachment> holdAttach,bloomAttach;
    int current=-1,base=48,sounding=-1,listening=-1;
    int count=0,lastReply=0,tempo=72,lastPan=-1;
    float replyFrequency=0;
    double until=0;
    bool running=false,armed=false;

    void makeButton (ButtonFace& b, const juce::String& text, int x, int y, int w, const juce::String& title)
    {
        b.setButtonText (text);
        b.setTitle (title);
        b.setMouseCursor (juce::MouseCursor::PointingHandCursor);
        addAndMakeVisible (b);
        b.setBounds (x,y,w,38);
    }
    void drawBloom (juce::Graphics& g) const
    {
        Rect strip (30,508,1020,68);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffe2f6ff),strip.getTopLeft(),
                                               juce::Colour (0xfff6fbff),strip.getTopRight(),false));
        g.fillRoundedRectangle (strip,12);
        g.setColour (border);
        g.drawRoundedRectangle (strip,12,1);
        g.setColour (running ? ice : ink);
        for (int i=0;i<4;++i)
        {
            juce::Path petal;
            petal.addEllipse (46,537,27,10);
            g.strokePath (petal,juce::PathStrokeType (.85f),juce::AffineTransform::rotation (i*pi*.25f,59.5f,542));
        }
        const auto mode = !running ? txt ("BLOOM ∞") : armed ? juce::String ("SUSTITUIR")
                    : txt ("BLOOM ∞  /  ") + juce::String (count) + "/16";
        label (g,{84,519,144,21},mode,12.4f,blue,juce::Justification::centredLeft,false,true);
        juce::String detail = !running ? txt ("Pulsa BLOOM para capturar") :
                             count==0 || armed ? "Toca una nota o un acorde" :
                             lastReply==0 ? "Esperando respuesta" : lastReply>12 ?
                             "1/1   " + fmt (replyFrequency,1) + " Hz" :
                             "1/1   +" + juce::String(lastReply) + " st";
        label (g,{84,539,197,25},detail,14.4f,dark,juce::Justification::centredLeft);
        label (g,{467,517,99,19},"Movimiento",12.f,ink,juce::Justification::centredLeft,false,true);
        label (g,{579,514,59,20},"PAN",13.f,ink,juce::Justification::centredLeft,true);
        label (g,{579,533,59,19},knobs[Parameter::pan].reading(),14,blue,juce::Justification::centredLeft,false,true);
        label (g,{579,550,74,20},"SYNC " + juce::String (tempo),11.5f,blue,juce::Justification::centredLeft,false,true);
        label (g,{633,558,40,15},"SLOW",9.6f,ink);
        label (g,{685,558,40,15},"FAST",9.6f,ink);
    }
    void openPresets()
    {
        juce::PopupMenu menu;
        for (int i=0;i<14;++i)
            menu.addItem (i+1,juce::String(i+1).paddedLeft ('0',2) + txt ("   ·   ") + txt(nv::presets[i].name),true,i==current);
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&preset).withMinimumWidth (235),
                            [safe=juce::Component::SafePointer<Panel> (this)] (int result)
                            {
                                if (safe != nullptr && result>0) safe->choose (result-1);
                            });
    }
    void stopPreview()
    {
        if (listening<0) return;
        proc.keyOff (listening);
        listening=-1;
        preview.setButtonText ("Escuchar");
    }
    void choose (int index)
    {
        stopPreview();
        keyboard.releaseAll();
        proc.selectPreset (index);
        current=-1;
        timerCallback();
    }
    void shift (int octaves)
    {
        keyboard.first=juce::jlimit (24,72,keyboard.first+12*octaves);
        minus.setEnabled (keyboard.first>24);
        plus.setEnabled (keyboard.first<72);
        keyboard.repaint();
        repaint (900,450,148,55);
    }
    double frequency (int note) const
    {
        return note>=128 ? (double)sol[juce::jlimit (0,8,note-128)]
                         : knobs[Parameter::tuning].getValue()*std::exp2 ((note-69)/12.);
    }
    void timerCallback() override
    {
        const int patch=juce::jlimit (0,13,proc.presetIndex());
        if (patch != current)
        {
            stopPreview();
            keyboard.releaseAll();
            current=patch;
            const auto& s = nv::presets[patch];
            preset.setTitle (txt (s.name));
            keyboard.pads=patch==4;
            keyboard.reference=s.note;
            keyboard.first=base=s.note/12*12;
            shift (0);
            const float defaults[] = {s.bright,s.detune,s.attack,s.release,s.rate,s.depth,s.space,30};
            for (size_t i=0;i<8;++i) knobs[i].setDoubleClickReturnValue (true,defaults[i]);
            knobs[Parameter::tuning].setDoubleClickReturnValue (true,s.tuning);
            repaint();
        }
        keyboard.refresh();
        const int note=proc.lastKey();
        const int n=note>=0 ? note : keyboard.pads ? 132 : keyboard.reference;
        const auto oldWave=wave.input;
        wave.update ({(float)frequency (n), note>=0?1.f:0.f, (float)waveform.getSelectedItemIndex(),
                      (float)knobs[0].getValue(),(float)knobs[4].getValue(),
                      (float)knobs[5].getValue(),(float)knobs[6].getValue()});
        if (sounding!=note || oldWave!=wave.input)
        {
            sounding=note;
            repaint (742,98,286,148);
        }
        const bool enabled=bloom.getToggleState();
        preview.setEnabled (!enabled && !hold.getToggleState());
        if (listening>=0 && (!preview.isEnabled() || juce::Time::getMillisecondCounterHiRes() >= until))
            stopPreview();

        const int bpm=juce::roundToInt(proc.tempo()), layers=proc.layers(), reply=proc.reply();
        const int pan=juce::roundToInt(knobs[Parameter::pan].getValue());
        const float hz=proc.replyHz();
        const bool replaceMode=proc.replacing();
        if (bpm!=tempo || pan!=lastPan || count!=layers || reply!=lastReply || replyFrequency!=hz ||
            running!=enabled || armed!=replaceMode)
        {
            tempo=bpm; lastPan=pan; count=layers; lastReply=reply; replyFrequency=hz;
            running=enabled; armed=replaceMode;
            bloom.setButtonText (running ? "STOP BLOOM" : txt ("BLOOM ∞"));
            replace.setButtonText (armed ? "Cancelar" : "Sustituir");
            replace.setEnabled (running && count>0);
            undo.setEnabled (running && count>1 && !armed);
            repaint (29,507,1022,71);
        }
    }
};

NeuravitEditor::NeuravitEditor (NeuravitProcessor& p)
    : juce::AudioProcessorEditor (p), panel (std::make_unique<Panel> (p))
{
    setOpaque (true);
    addAndMakeVisible (*panel);
    setResizable (true,true);
    if (auto* limits=getConstrainer()) limits->setFixedAspectRatio ((double)width/height);
    setResizeLimits (810,585,1620,1170);
    setSize (972,702);
}

NeuravitEditor::~NeuravitEditor() = default;

void NeuravitEditor::paint (juce::Graphics& g) { g.fillAll (snow); }

void NeuravitEditor::resized()
{
    const float scale=juce::jmin (getWidth()/(float)width,getHeight()/(float)height);
    panel->setTransform (juce::AffineTransform::scale (scale).translated (
                           (getWidth()-width*scale)*.5f,(getHeight()-height*scale)*.5f));
}
