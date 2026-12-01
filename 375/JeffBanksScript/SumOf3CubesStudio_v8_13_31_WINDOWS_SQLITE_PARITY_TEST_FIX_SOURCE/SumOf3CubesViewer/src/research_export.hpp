#pragma once
// Small, reproducible research export. Summaries reflect the loaded dataset,
// which is labelled as a sample whenever sampleStride > 1.
#include "research_views.hpp"
#include "staged_output.hpp"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <numeric>
#include <sstream>
#include <vector>
#include <stdexcept>

namespace sum3::research
{
inline void exportSliceSummary(const Dataset& data, const Atlas& atlas,
                               const std::filesystem::path& output)
{
    io::StagedOutput staged(output);
    std::ofstream out(staged.temporaryPath(),std::ios::binary|std::ios::trunc);
    if(!out)throw std::runtime_error("Cannot create summary CSV");
    out << "slice_index,abs_x,displayed_records,branch_plus_minus_minus,"
           "branch_minus_plus_plus,minimum_abs_k,x,y,z,k,preview_stride\n";
    const auto quoted=[](const std::string& value)
    {
        std::string text="\"";
        for(char c:value){if(c=='\"')text.push_back('\"');text.push_back(c);}
        return text+"\"";
    };
    for(std::size_t i=0;i<atlas.slices.size();++i)
    {
        const auto& s=atlas.slices[i];
        if(!s.present())continue;
        const auto& record=data.metadata.at(s.minimumIndex);
        out << i << ',' << quoted(record.absX) << ',' << s.count << ','
            << s.branches[0] << ',' << s.branches[1] << ','
            << quoted(s.minimumAbsK) << ',' << quoted(record.x) << ','
            << quoted(record.y) << ',' << quoted(record.z) << ','
            << quoted(record.k) << ',' << data.sampleStride << '\n';
    }
    out.flush();
    if(!out)throw std::runtime_error("Could not finish summary CSV");
    out.close();
    if(!out)throw std::runtime_error("Could not close summary CSV");
    staged.publish();
}

inline std::string escapeHtml(const std::string& value)
{
    std::string out;
    for (const char character : value)
    {
        switch(character)
        {
            case '&':out+="&amp;";break;
            case '<':out+="&lt;";break;
            case '>':out+="&gt;";break;
            case '"':out+="&quot;";break;
            case '\'':out+="&#39;";break;
            default:out+=character;break;
        }
    }
    return out;
}
inline std::string formatNumber(std::size_t number)
{
    auto digits=std::to_string(number);
    for(std::size_t index=digits.size();index>3;index-=3)
        digits.insert(index-3,",");
    return digits;
}

// A single self-contained report opens in any browser, including devices
// incapable of smooth 3D OpenGL. Each heatmap mark is an observed-data bin;
// no interpolation, re-solving or synthetic values are introduced.
inline void exportResearchReport(const Dataset& data, const Atlas& atlas,
                                 const std::filesystem::path& output)
{
    io::StagedOutput staged(output);
    std::ofstream out(staged.temporaryPath(),std::ios::binary|std::ios::trunc);
    if(!out)throw std::runtime_error("Cannot create offline research report");
    out << R"HTML(<!doctype html><html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>SumOf3Cubes | Scientific field report</title>
<style>
:root{color-scheme:dark;--bg:#0a121e;--panel:#122236;--border:#29445a;--text:#e5f0fa;--muted:#97b1c5;--aqua:#61d6c8;--gold:#f7c276;--red:#f19b88}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--text);font-family:system-ui,'Segoe UI',sans-serif;line-height:1.5}
main{width:min(1200px,calc(100% - 38px));margin:auto;padding:42px 0 76px}
h1{font-size:clamp(30px,4vw,54px);letter-spacing:-.045em;line-height:1.1;margin:12px 0 14px}
h2{font-size:22px;letter-spacing:-.02em;margin:0 0 8px}p{margin:8px 0 18px;color:var(--muted)}
.toolbar{display:flex;flex-wrap:wrap;align-items:center;gap:9px;margin:14px 0 4px}button,input{font:inherit}button{padding:9px 15px;border:1px solid #3b566d;border-radius:7px;background:#1b3146;color:var(--text);cursor:pointer}button[aria-pressed="true"]{border-color:var(--aqua);color:#0a181b;background:var(--aqua);font-weight:700}button:focus-visible,input:focus-visible{outline:3px solid var(--gold);outline-offset:2px}input{width:100%;max-width:360px;padding:10px 12px;color:var(--text);background:#0b1d30;border:1px solid #486177;border-radius:7px}.legend{margin-left:auto;font-size:13px;color:var(--muted)}.inspector{margin:12px 0 0;padding:13px 16px;background:#0a2031;border:1px solid #305268;border-radius:9px;color:var(--text);font-variant-numeric:tabular-nums;min-height:52px}.cell-hover{cursor:pointer}svg .cell-hover:focus{outline:none;stroke:#fff;stroke-width:2px}.table-filter{margin:12px 0;display:flex;gap:12px;flex-wrap:wrap;align-items:center}.table-filter label{font-size:13px;color:var(--muted)}
.eyebrow{color:var(--aqua);font-size:13px;font-weight:700;letter-spacing:.15em;text-transform:uppercase}
.notice{padding:15px 18px;border:1px solid var(--border);border-left:4px solid var(--gold);background:#162538;border-radius:7px}
.cards{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:12px;margin:26px 0}
.card,.panel{background:var(--panel);border:1px solid var(--border);border-radius:12px}
.card{padding:20px}.card small{display:block;color:var(--muted);font-size:13px;margin-bottom:7px}.card strong{font-size:clamp(20px,2.3vw,29px);letter-spacing:-.03em}
.panel{padding:24px;margin:20px 0}.tag{font-size:12px;font-weight:700;letter-spacing:.1em;text-transform:uppercase;color:var(--aqua)}
.visual{width:100%;height:auto;display:block;background:#0b1929;border-radius:8px;border:1px solid #2b4057;margin-top:18px}
.axis{font-size:14px;color:var(--muted);display:flex;justify-content:space-between;gap:20px;flex-wrap:wrap}
.branch{display:grid;grid-template-columns:180px minmax(0,1fr) 100px;align-items:center;gap:13px;margin:13px 0;color:var(--muted)}
.meter{height:16px;background:#1c3246;border-radius:4px;overflow:hidden}.meter i{height:100%;display:block}
.table-scroll{overflow-x:auto}table{border-collapse:collapse;width:100%;font-size:13px;white-space:nowrap}
th,td{padding:10px 13px;text-align:left;border-bottom:1px solid var(--border)}th{color:var(--muted);font-weight:600}td{font-variant-numeric:tabular-nums}tbody tr:hover{background:#1c364c}
footer{padding-top:28px;color:var(--muted);font-size:13px}code{color:var(--gold)}
@media(max-width:700px){.cards{grid-template-columns:repeat(2,minmax(0,1fr))}.panel{padding:15px}.branch{grid-template-columns:1fr 2fr auto}}
@media print{.toolbar,.table-filter{display:none}:root{color-scheme:light}body{background:white;color:black}.card,.panel{background:white;color:black;border-color:#bbc}.notice{background:white}.visual{background:#142338}footer,p{color:#445}}
</style></head><body><main>
<div class="eyebrow">SUM / THREE CUBES &nbsp;·&nbsp; RESEARCH ATLAS</div>
<h1>Scientific field report</h1>
<p>Observed three-cube samples · exact stored integer minima · signed branch comparison</p>
)HTML";
    out << "<div class=\"notice\"><strong>Interpretation:</strong> "
        << (data.sampleStride>1 ?
           "DISPLAY SUBSAMPLE — this report covers only the loaded observations, "
           "not the complete SQLite dataset. Do not treat minima as full-scan minima."
          :"Complete loaded view — minima are over observed records only, not "
           "over unsampled mathematical coordinates.")
        << " Ratio positions use exact X/Y fractions reconstructed from stored "
           "integer coordinates; displayed decimal ratio ticks are approximate. "
           "The graphics are aggregations, not new solutions.</div>";
    const auto card=[&](const char* caption,const std::string& value)
    {
        out << "<div class=\"card\"><small>"<<caption<<"</small><strong>"
            <<escapeHtml(value)<<"</strong></div>";
    };
    out << "<div class=\"cards\">";
    card("Observed points",formatNumber(atlas.total));
    card("|X| slices",formatNumber(atlas.slices.size()));
    card("Branch (+,-,-)",formatNumber(atlas.branchTotals[0].count));
    card("Branch (-,+,+)",formatNumber(atlas.branchTotals[1].count));
    out << "</div>";
    out << R"HTML(<section class="panel"><div class="tag">01 / Domain structure</div>
<h2>Minimum observed |K| by ratio and slice</h2>
<p>Gold marks smaller magnitudes; violet represents larger magnitudes. Blank cells contain no observations.
Click a cell to inspect exact source coordinates. Switch between minimum observed |K| and observation density. This is a binned map, not an interpolated surface.</p>
<div class="toolbar" role="group" aria-label="Heatmap colouring"><button type="button" id="mode-k" aria-pressed="true">Minimum |K|</button><button type="button" id="mode-density" aria-pressed="false">Observation density</button><span id="heatmap-legend" class="legend">Gold = smaller observed |K| · violet = larger</span></div>
<svg id="heatmap" class="visual" viewBox="0 0 960 560" role="img" aria-label="Binned minimum absolute K heatmap over XYRatio and absolute X slice" xmlns="http://www.w3.org/2000/svg">
<rect width="960" height="560" fill="#0b1929"/>
)HTML";
    constexpr int cols=Atlas::columns,rows=Atlas::rows;
    for(int y=0;y<rows;++y)
    {
        for(int x=0;x<cols;++x)
        {
            const auto& cell=atlas.cell(x,y);
            if(!cell.present())continue;
            const double t=std::clamp(cell.logMinK/15.0,0.0,1.0);
            const int red=int(std::lround(245-140*t));
            const int green=int(std::lround(189-132*t));
            const int blue=int(std::lround(100+142*t));
            const auto& sample=data.metadata.at(cell.minimumIndex);
            out << "<rect x=\"" <<x*10<<"\" y=\""<<y*10
                <<"\" width=\"9.6\" height=\"9.6\" class=\"cell-hover\" data-count=\""<<cell.count<<"\" data-log=\""<<cell.logMinK<<"\" fill=\"rgb("
                <<red<<","<<green<<","<<blue<<")\"><title>Ratio bin "
                <<x<<" / slice bin "<<y<<" | count "<<cell.count
                <<" | min observed |K| "<<escapeHtml(cell.minimumAbsK)
                <<" | X "<<escapeHtml(sample.x)<<" | Y "<<escapeHtml(sample.y)
                <<" | Z "<<escapeHtml(sample.z)<<" | K "<<escapeHtml(sample.k)
                <<"</title></rect>\n";
        }
    }
    out << "</svg><div id=\"cell-inspector\" class=\"inspector\" aria-live=\"polite\">Select a populated square to inspect its exact observed minimum and source coordinates.</div><div class=\"axis\"><span>XYRatio (approx): "
        <<std::setprecision(17)<<atlas.ratioMinimum<<" (left)</span><span>XYRatio (approx): "
        <<atlas.ratioMaximum<<" (right)</span></div>"
        << "<p>Exact X/Y bounds: <code>"
        << escapeHtml(atlas.ratioMinimumExact.get_str())
        << "</code> to <code>"
        << escapeHtml(atlas.ratioMaximumExact.get_str()) << "</code></p>";
    out << "<p>Vertical: sorted |X| slice index, smallest at top. The axis is an "
           "ordinal slice index, not physical X distance.</p></section>";
    out << R"HTML(<section class="panel"><div class="tag">02 / Signed symmetry</div>
<h2>Branch balance</h2><p>Identical count scale. Branch proportions describe the loaded observations.</p>)HTML";
    const std::size_t maximum=std::max<std::size_t>(1,
        std::max(atlas.branchTotals[0].count,atlas.branchTotals[1].count));
    for(int branch=0;branch<2;++branch)
    {
        const int width=int(std::lround(100.0*double(atlas.branchTotals[branch].count)/double(maximum)));
        out << "<div class=\"branch\"><span>"<<(branch==0?"(+,-,-)":"(-,+,+)")
            <<"</span><div class=\"meter\"><i style=\"width:"<<width
            <<"%;background:"<<(branch==0?"#61d6c8":"#f19b88")
            <<"\"></i></div><strong>"<<formatNumber(atlas.branchTotals[branch].count)
            <<"</strong></div>";
    }
    out << "</section>";
    out << R"HTML(<section class="panel"><div class="tag">03 / Layer occupancy</div>
<h2>Slice distribution</h2><p>Observed count per consecutive slice-index bucket.
Bars encode counts on a common scale, independently of how far apart original X values are.</p>
<svg class="visual" viewBox="0 0 960 220" role="img" aria-label="Observation counts by slice-index bucket" xmlns="http://www.w3.org/2000/svg">
<rect width="960" height="220" fill="#0b1929"/>
)HTML";
    constexpr int buckets=120;
    std::array<std::size_t,buckets> counts{};
    for(std::size_t i=0;i<atlas.slices.size();++i)
        counts[std::min<std::size_t>(buckets-1,
            i*buckets/std::max<std::size_t>(1,atlas.slices.size()))]+=atlas.slices[i].count;
    const std::size_t peak=std::max<std::size_t>(1,*std::max_element(counts.begin(),counts.end()));
    for(int i=0;i<buckets;++i)
    {
        const auto height=int(std::lround(188.0*double(counts[i])/double(peak)));
        out << "<rect x=\""<<i*8<<"\" y=\""<<202-height
            <<"\" width=\"6.5\" height=\""<<height
            <<"\" fill=\"#60c5c6\"><title>Slice bin "<<i
            <<"; "<<counts[i]<<" observed records</title></rect>";
    }
    out << "</svg><div class=\"axis\"><span>Smallest |X| slice</span>"
           "<span>Largest |X| slice</span></div></section>";
    out << R"HTML(<section class="panel"><div class="tag">04 / Prioritized observations</div>
<h2>Smallest |K| in each populated slice</h2>
<p>The following 30 rows are the smallest exact-magnitude observations across slice minima.
Multiple observations can share a magnitude. This is not a proof of optimality.</p>
<div class="table-filter"><label for="row-search">Filter the 30 observations</label><input id="row-search" type="search" placeholder="Search X, Y, Z, K, branch, slice" autocomplete="off"><span id="filtered-count" class="legend" aria-live="polite">30 observations</span></div>
<div class="table-scroll"><table id="minima-table"><thead><tr><th>|K|</th><th>Slice</th><th>|X|</th><th>X</th><th>Y</th><th>Z</th><th>Signed K</th><th>Branch</th></tr></thead><tbody>)HTML";
    std::vector<std::size_t> order;
    for(std::size_t i=0;i<atlas.slices.size();++i)
        if(atlas.slices[i].present())order.push_back(i);
    std::sort(order.begin(),order.end(),[&](std::size_t a,std::size_t b)
    {
        const auto& lhs=atlas.slices[a].minimumAbsK;
        const auto& rhs=atlas.slices[b].minimumAbsK;
        if(lhs==rhs)return a<b;
        return integerMagnitudeLess(lhs,rhs);
    });
    for(std::size_t i=0;i<std::min<std::size_t>(30,order.size());++i)
    {
        const auto slice=order[i];
        const auto& summary=atlas.slices[slice];
        const auto& point=data.metadata.at(summary.minimumIndex);
        out << "<tr><td>"<<escapeHtml(summary.minimumAbsK)<<"</td><td>"<<slice
            <<"</td><td>"<<escapeHtml(point.absX)<<"</td><td>"
            <<escapeHtml(point.x)<<"</td><td>"<<escapeHtml(point.y)
            <<"</td><td>"<<escapeHtml(point.z)<<"</td><td>"
            <<escapeHtml(point.k)<<"</td><td>"<<escapeHtml(point.branch)<<"</td></tr>";
    }
    out << "</tbody></table></div></section>";
    // Deliberately self-contained: the report requires neither a network nor
    // WebGL and can run offline on hardware unable to render the 3D viewer.
    out << R"HTML(<script>
(() => {
  'use strict';
  const heatmap = document.getElementById('heatmap');
  const cells = [...heatmap.querySelectorAll('rect[data-count]')];
  const modeK = document.getElementById('mode-k');
  const modeDensity = document.getElementById('mode-density');
  const legend = document.getElementById('heatmap-legend');
  const inspector = document.getElementById('cell-inspector');
  const maxCount = Math.max(1, ...cells.map(c => Number(c.dataset.count)));
  const clamp = (n, lo, hi) => Math.max(lo, Math.min(hi, n));
  let selected = null;
  function selectCell(rect) {
    if (selected) {selected.removeAttribute('stroke'); selected.removeAttribute('stroke-width');}
    selected = rect;
    selected.setAttribute('stroke', '#fff'); selected.setAttribute('stroke-width', '2.5');
    inspector.textContent = rect.querySelector('title')?.textContent || 'No scientific information for this cell';
  }
  heatmap.addEventListener('click', event => {
    const cell = event.target.closest('rect[data-count]');
    if (cell && heatmap.contains(cell)) selectCell(cell);
  });
  // Keyboard focus belongs to the entire chart, not to thousands of marks.
  // The exact-value table remains a non-mouse way to inspect observations.
  heatmap.setAttribute('tabindex', '0');
  heatmap.addEventListener('keydown', event => {
    if (event.key === 'Enter' && cells.length) {
      event.preventDefault(); selectCell(selected || cells[0]);
    }
    if (event.key === 'ArrowRight' || event.key === 'ArrowLeft') {
      event.preventDefault();
      const direction = event.key === 'ArrowRight' ? 1 : -1;
      const index = selected ? cells.indexOf(selected) : (direction > 0 ? -1 : 0);
      selectCell(cells[(index + direction + cells.length) % cells.length]);
    }
  });
  function updateMode(density) {
    modeK.setAttribute('aria-pressed', String(!density));
    modeDensity.setAttribute('aria-pressed', String(density));
    legend.textContent = density
      ? 'Dark = fewer observed points · aqua = more (log scale)'
      : 'Gold = smaller observed |K| · violet = larger';
    for (const cell of cells) {
      if (!density) {
        const t = clamp(Number(cell.dataset.log) / 15, 0, 1);
        cell.setAttribute('fill', `rgb(${Math.round(245-140*t)},${Math.round(189-132*t)},${Math.round(100+142*t)})`);
      } else {
        const t = clamp(Math.log1p(Number(cell.dataset.count)) / Math.log1p(maxCount), 0, 1);
        cell.setAttribute('fill', `rgb(${Math.round(22+70*t)},${Math.round(38+170*t)},${Math.round(65+132*t)})`);
      }
    }
  }
  modeK.addEventListener('click', () => updateMode(false));
  modeDensity.addEventListener('click', () => updateMode(true));
  const search = document.getElementById('row-search');
  const tableRows = [...document.querySelectorAll('#minima-table tbody tr')];
  const count = document.getElementById('filtered-count');
  search.addEventListener('input', () => {
    const query = search.value.trim().toLocaleLowerCase();
    let visible = 0;
    for (const row of tableRows) {
      const matches = row.textContent.toLocaleLowerCase().includes(query);
      row.hidden = !matches;
      if (matches) visible++;
    }
    count.textContent = `${visible} of ${tableRows.length} observations`;
  });
  count.textContent = `${tableRows.length} observations`;
})();
</script>)HTML";
    out << "<footer>SumOf3Cubes Studio · Offline scientific visualization · "
        << "display stride "<<data.sampleStride<<" · loaded SQL rows "<<data.loadedRows
        <<" · skipped rows "<<data.skippedRows
        <<" · reference rows "<<data.referenceRows
        <<" · exact stored integer minima; no network resources. "
        << "View the SQLite database for full original evidence.</footer></main></body></html>";
    out.flush();
    if(!out)throw std::runtime_error("Could not finish offline research report");
    out.close();
    if(!out)throw std::runtime_error("Could not close offline research report");
    staged.publish();
}

}
