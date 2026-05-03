t <html><head><title>AD Input</title>
t <script language=JavaScript type="text/javascript" src="xml_http.js"></script>
t <script language=JavaScript type="text/javascript">
# Define URL and refresh timeout
t var formUpdate = new periodicObj("ad.cgx", 1000);
t function plotADGraph() {
t  adVal = document.getElementById("ad_value").value;
t  numVal = parseInt(adVal, 16);
t  voltsVal = (3.3*numVal)/4096;
t  tempVal = 15.625 * voltsVal - 5;
t  document.getElementById("ad_value").value = tempVal.toFixed(1) + ' °C';
t }
t function periodicUpdateAd() {
t   updateMultiple(formUpdate,plotADGraph);
t   setTimeout(periodicUpdateAd, formUpdate.period);
t }
t periodicUpdateAd();
t </script></head>
i pg_header.inc
t <h2 align="center"><br>AD Converter Input</h2>
t <p><font size="2">This page allows you to monitor AD input value in numeric
t  and graphics form. Periodic screen update is based on <b>xml</b> technology.
t  This results in smooth flicker-free screen update.<br><br>
t  Turn potentiometer on an evaluation board clockwise or counterclockwise
t  and observe the change of AD value on the screen.</font></p>
t <form action="ad.cgi" method="post" name="ad">
t <input type="hidden" value="ad" name="pg">
t <table border=0 width=99%><font size="3">
t <tr style="background-color: #aaccff">
t  <th width=15%>Acondicionador</th>
t  <th width=15%>Medidas</th>
t <tr><td><img src="pabb.gif">RTD:</td>
t   <td align="center">
t <input type="text" readonly style="background-color: transparent; border: 0px"
c g 1  size="10" id="ad_value" value="%5.1f °C"></td>
t </font></table>
t </p></form>
i pg_footer.inc
. End of script must be closed with period
