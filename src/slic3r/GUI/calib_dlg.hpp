#ifndef slic3r_calib_dlg_hpp_
#define slic3r_calib_dlg_hpp_

#include "wxExtensions.hpp"
#include "GUI_Utils.hpp"
#include "Widgets/RadioBox.hpp"
#include "Widgets/Button.hpp"
#include "Widgets/RoundedRectangle.hpp"
#include "Widgets/Label.hpp"
#include "Widgets/CheckBox.hpp"
#include "Widgets/ComboBox.hpp"
#include "Widgets/TextInput.hpp"
#include "GUI_App.hpp"
#include "wx/hyperlink.h"
#include <wx/radiobox.h>
#include <wx/spinctrl.h>
#include <wx/choice.h>
#include "libslic3r/Calib.hpp"
#include "libslic3r/Inlay.hpp"
#include <wx/filepicker.h>

namespace Slic3r { namespace GUI {

class PA_Calibration_Dlg : public DPIDialog
{
public:
    PA_Calibration_Dlg(wxWindow* parent, wxWindowID id, Plater* plater);
    ~PA_Calibration_Dlg();
    void on_dpi_changed(const wxRect& suggested_rect) override;
	void on_show(wxShowEvent& event);
protected:
    void reset_params();
	virtual void on_start(wxCommandEvent& event);
	virtual void on_extruder_type_changed(wxCommandEvent& event);
	virtual void on_method_changed(wxCommandEvent& event);

protected:
	bool m_hasBowdenExtruder{false};
	int  m_bowdenExtruderId{-1};
	Calib_Params m_params;

	wxRadioBox* m_rbExtruderType{nullptr};
	wxRadioBox* m_rbMethod;
	TextInput* m_tiStartPA;
	TextInput* m_tiEndPA;
	TextInput* m_tiPAStep;
	CheckBox* m_cbPrintNum;
	Button* m_btnStart;

	Plater* m_plater;
};

class Temp_Calibration_Dlg : public DPIDialog
{
public:
    Temp_Calibration_Dlg(wxWindow* parent, wxWindowID id, Plater* plater);
    ~Temp_Calibration_Dlg();
    void on_dpi_changed(const wxRect& suggested_rect) override;

protected:
    
    virtual void on_start(wxCommandEvent& event);
    virtual void on_filament_type_changed(wxCommandEvent& event);
    Calib_Params m_params;

    wxRadioBox* m_rbFilamentType;
    TextInput* m_tiStart;
    TextInput* m_tiEnd;
    TextInput* m_tiStep;
    Button* m_btnStart;
    Plater* m_plater;
};

class MaxVolumetricSpeed_Test_Dlg : public DPIDialog
{
public:
    MaxVolumetricSpeed_Test_Dlg(wxWindow* parent, wxWindowID id, Plater* plater);
    ~MaxVolumetricSpeed_Test_Dlg();
    void on_dpi_changed(const wxRect& suggested_rect) override;

protected:

    virtual void on_start(wxCommandEvent& event);
    Calib_Params m_params;

    TextInput* m_tiStart;
    TextInput* m_tiEnd;
    TextInput* m_tiStep;
    Button* m_btnStart;
    Plater* m_plater;
};

class VFA_Test_Dlg : public DPIDialog {
public:
    VFA_Test_Dlg(wxWindow* parent, wxWindowID id, Plater* plater);
    ~VFA_Test_Dlg();
    void on_dpi_changed(const wxRect& suggested_rect) override;

protected:
    virtual void on_start(wxCommandEvent& event);
    Calib_Params m_params;

    TextInput* m_tiStart;
    TextInput* m_tiEnd;
    TextInput* m_tiStep;
    Button* m_btnStart;
    Plater* m_plater;
};


class Retraction_Test_Dlg : public DPIDialog
{
public:
    Retraction_Test_Dlg (wxWindow* parent, wxWindowID id, Plater* plater);
    ~Retraction_Test_Dlg ();
    void on_dpi_changed(const wxRect& suggested_rect) override;

protected:

    virtual void on_start(wxCommandEvent& event);
    Calib_Params m_params;

    TextInput* m_tiStart;
    TextInput* m_tiEnd;
    TextInput* m_tiStep;
    Button* m_btnStart;
    Plater* m_plater;
};


// Two prints for a new filament: a temperature tower, then one plate for flow, pressure advance,
// retraction and max volumetric speed. Reading the plate writes the values into the filament preset.
class NewFilament_Wizard_Dlg : public DPIDialog
{
public:
    NewFilament_Wizard_Dlg(wxWindow *parent, Plater *plater);
    void on_dpi_changed(const wxRect &suggested_rect) override {}

private:
    void apply();

    Plater           *m_plater;
    NewFilamentCalib  m_calib; // of the last plate built, mvs empty if none
    wxSpinCtrl       *m_temp{nullptr};
    wxChoice         *m_flow{nullptr};
    wxSpinCtrlDouble *m_pa_h{nullptr};
    wxSpinCtrlDouble *m_retract_h{nullptr};
    wxChoice         *m_mvs{nullptr};
    wxStaticText     *m_result{nullptr};
};


// Print into a laser engraved pocket: an L shaped fence, a pause to drop the blank in, then the art in one layer.
class InlayJig_Dlg : public DPIDialog
{
public:
    InlayJig_Dlg(wxWindow *parent, Plater *plater);
    void on_dpi_changed(const wxRect &suggested_rect) override {}

private:
    Plater             *m_plater;
    wxFilePickerCtrl   *m_svg{nullptr};
    wxSpinCtrlDouble   *m_w{nullptr}, *m_d{nullptr}, *m_h{nullptr}, *m_lh{nullptr}, *m_depth{nullptr};
    wxSpinCtrlDouble   *m_scale{nullptr}, *m_ox{nullptr}, *m_oy{nullptr};
    wxStaticText       *m_result{nullptr};
    InlayParams         params() const;
    void                update_result();
};

}} // namespace Slic3r::GUI

#endif
