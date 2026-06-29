using System;
using System.Collections.Generic;
using System.Linq;
using System.Text;

using System.Data;

using System.Configuration;
using System.IO;
using System.Data.OleDb;
using System.Reflection;


namespace BLL
{
    //public delegate void ShowMsgDelegate(String v, int type);
    /// <summary>
    /// 此版本为为了DB2改的通信程序
    /// 此处修改了sql语句
    /// 1.SQL语句变量的变化
    ///     原来Oracle的变量是desno=:desno
    ///     现在改为desno=?来代表变量
    /// 2.DB2的时间好像哟所变化
    /// </summary>
    public class MessageBLL
    {
        private const string SELECT_SQL = "*";

        private const string SELECT1_SQL = "*";


        private const string Insert_Test_SQL = "*";

        //private const string SELECT_Test_SQL = "select desno from T_SJ_SLAG_RESULT";
        private const string Delete_Test_SQL = "*";


        private const string SELECT_LADLENO_SQL = "*";


        private const string UPDATE_SQL = "*";

        private const string DELETE_SQL = "*";
        private static string Conn1 = ConfigurationManager.ConnectionStrings["conn1"].ConnectionString;
    }
}
