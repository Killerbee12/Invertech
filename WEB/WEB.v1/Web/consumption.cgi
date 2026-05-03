t <html><head><title>AD Input</title>
t <script language=JavaScript type="text/javascript" src="xml_http.js"></script>
t <script language=JavaScript type="text/javascript">
# Define URL and refresh timeout
t var formUpdate = new periodicObj("consumption.cgx", 1000);
t function plotConsumption() {
t  adVal = document.getElementById("consum_amps").value;
t  numVal = parseInt(adVal, 16);
t  voltsVal = (3.3*numVal)/4096;
t  ampsVal = (0.1*voltsVal)/40;
t  tableSize = (numVal*100/4096);
t  document.getElementById("consum_table").style.width = (tableSize + '%');
t  document.getElementById("consum_amps").value = (ampsVal.toFixed(3) + ' A');
t }
t function periodicUpdateConsumption() {
t   updateMultiple(formUpdate,plotConsumption);
t   setTimeout(periodicUpdateConsumption, formUpdate.period);
t }
t periodicUpdateConsumption();
t </script></head>
i pg_header.inc
t <h2 align="center"><br>AD Converter Input</h2>
t <p><font size="2">This page allows you to monitor AD input value in numeric
t  and graphics form. Periodic screen update is based on <b>xml</b> technology.
t  This results in smooth flicker-free screen update.<br><br>
t  Turn potentiometer on an evaluation board clockwise or counterclockwise
t  and observe the change of AD value on the screen.</font></p>
t <form action="consumption.cgi" method="post" name="ad">
t <input type="hidden" value="ad" name="pg">
t <table border=0 width=99%><font size="3">
t <tr style="background-color: #aaccff">
t  <th width=15%>Item</th>
t  <th width=15%>Amps</th>
t  <th width=55%>Bargraph</th></tr>
t <tr><td><img src="pabb.gif">Consumption:</td>
t <td align="center"><input type="text" readonly style="background-color: transparent; border: 0px"
c e 1  size="10" id="consum_amps" value="%5.3f A"></td>
t <td height=50><table bgcolor="#FFFFFF" border="2" cellpadding="0" cellspacing="0" width="100%"><tr>
c e 2 <td><table id="consum_table" style="width: %d%%" border="0" cellpadding="0" cellspacing="0">
t <tr><td bgcolor="#0000FF">&nbsp;</td></tr></table></td></tr></table></td></tr>
t </font></table>
t </form>
i pg_footer.inc
. End of script must be closed with period
