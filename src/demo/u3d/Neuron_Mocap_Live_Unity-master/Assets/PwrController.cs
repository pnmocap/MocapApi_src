using System.Collections;
using System.Collections.Generic;
using UnityEngine;

public class PwrController : MonoBehaviour
{
    public int pwrId;
    // Start is called before the first frame update
    void Start()
    {
        
    }

    // Update is called once per frame
    void Update()
    {
        if (MocapApiManager.pwrDicRot.ContainsKey(pwrId))
        {
            transform.position = MocapApiManager.pwrDicPos[pwrId];
            transform.rotation = MocapApiManager.pwrDicRot[pwrId];
        }
    }
}
