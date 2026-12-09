#include "qcfQuickTourDialog.h"

#include <QDialogButtonBox>
#include <QTabWidget>
#include <QTextBrowser>
#include <QVBoxLayout>

namespace
{
    // One page: a title line and a two-column table (what to do / what it does).
    QString Page(const QString& intro, const QList<QPair<QString, QString>>& rows)
    {
        QString html = "<p style='margin-bottom:8px'>" + intro + "</p>"
                       "<table cellspacing='0' cellpadding='5' width='100%'>";
        bool shade = false;
        for (const auto& row : rows)
        {
            html += QString("<tr style='background:%1'><td width='38%' style='white-space:nowrap'><b>%2</b></td>"
                            "<td>%3</td></tr>")
                        .arg(shade ? "rgba(127,127,127,0.12)" : "transparent", row.first, row.second);
            shade = !shade;
        }
        return html + "</table>";
    }

    QTextBrowser* Browser(const QString& html, QWidget* parent)
    {
        auto* browser = new QTextBrowser(parent);
        browser->setOpenExternalLinks(false);
        browser->setHtml(html);
        return browser;
    }
}

qcfQuickTourDialog::qcfQuickTourDialog(QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle("Quick Tour");
    resize(640, 480);

    auto* tabs = new QTabWidget(this);

    tabs->addTab(Browser(Page(
        "A project is a list of <b>stations</b>; each station has a <b>Work piece</b>, a <b>Punch</b> and a "
        "<b>Die</b> group of <b>sections</b>. Punch and die sections are cut out of the work piece.",
        {
            { "Click", "Select an item; the Properties panel shows it." },
            { "Ctrl + click", "Add an item to the selection, or take it out." },
            { "Shift + click", "Select a range of items." },
            { "Several selected", "Properties shows the values they share; one marked &ne; differs. A new value is set on all of them." },
            { "Right click on an item", "Its menu: Add Station, add a section, Duplicate, Copy to Punch / Die, Match Volume, Delete." },
            { "Right click on the project or the empty area", "Expand All / Collapse All." },
            { "Drag a station", "Move it to another place in the station list." },
            { "Drag a section", "Move it within its group, onto another group (Work piece / Punch / Die) or to another station." },
            { "Ctrl while dropping a section", "Copy it instead of moving it." },
            { "Group node: Sort method", "Bottom to top or top to bottom: which end the first section of the list sits at." },
            { "Name", "Change a name in the Properties panel." },
        }), tabs), "Project tree");

    tabs->addTab(Browser(Page(
        "The 3D view shows every station side by side; transfer arrows run between them.",
        {
            { "Left drag", "Rotate the view." },
            { "Middle drag / Shift + left drag", "Pan." },
            { "Mouse wheel / right drag", "Zoom." },
            { "Ctrl + left drag", "Spin around the viewing direction." },
            { "Click on a part", "Select the section under the mouse (in the tree too)." },
            { "Ctrl + click on a part", "Add that section to the selection, or take it out." },
            { "Click on empty space", "Clear the selection." },
            { "Right click", "Zoom Fit." },
            { "Drag a handle (one section selected)", "Change a dimension directly; the value is shown while dragging." },
            { "After a handle drag", "Type an exact value in the box and press Enter; Esc closes the box." },
            { "Ribbon View group", "Standard views, Section View (parts cut in half, with top views and dimensions), Volume Text, Dimensions." },
        }), tabs), "3D view");

    tabs->addTab(Browser(Page(
        "Shortcuts work in the whole window.",
        {
            { "Ctrl + N", "New project" },
            { "Ctrl + O", "Open a project" },
            { "Ctrl + S", "Save" },
            { "Ctrl + Shift + S", "Save As" },
            { "Ctrl + W", "Close the project (asks to save changes)" },
            { "Ctrl + Z", "Undo" },
            { "Ctrl + Y", "Redo" },
            { "Alt + Up / Alt + Down", "Move the selected station or section up / down" },
            { "Ctrl + Tab / Ctrl + Shift + Tab", "Next / previous project tab" },
            { "Comma in a number box", "Taken as the decimal point." },
        }), tabs), "Keyboard");

    tabs->addTab(Browser(Page(
        "A few things worth knowing.",
        {
            { "Match Volume", "Choose a master and a slave station; the slave's top work piece section gets the height that gives the master's volume." },
            { "Overlap into previous", "A section can reach into the one before it; the volume counts the overlap once." },
            { "Changing a section's type", "Values the new type also has (height, taper, rotation, overlap, ...) are kept." },
            { "Transition Simulation", "Analysis group: watch the part travel from one station to another; Back / Next step through the transfers." },
            { "Renumber Stations", "Transfer group: default names (Station n) follow the order again." },
            { "Export STEP", "File group: one part per station, the work piece after the cut." },
            { "Examples", "File group: ready-made projects to start from." },
        }), tabs), "Tips");

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto* layout = new QVBoxLayout(this);
    layout->addWidget(tabs);
    layout->addWidget(buttons);
}
